// SPDX-License-Identifier: GPL-3.0-only

#include "eager_dispatcher.hpp"

#include "launch.hpp"

#include <rexlib/core/binary/bit.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_properties.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <core/logger.hpp>
#include <core/config.hpp>
#include <core/hardware/memory_allocator_table.hpp>
#include <core/ndarray/array_implementation.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

/**
 * @brief Compute the outputs that the inputs of an operation call for.
 *
 * @throws std::invalid_argument When the inputs are not admissible.
 * @throws std::out_of_range When the operation names an axis beyond the rank
 * of the inputs.
 */
template <std::size_t N>
boost::container::small_vector<operand_specification, N>
deduce_outputs(
	const operation &op,
	std::size_t output_count,
	span<const const_array_ref> input_operands,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	boost::container::small_vector<
		operand_specification,
		REXLIB_SMALL_INPUT_OPERAND_COUNT
	> inputs;
	inputs.reserve(input_operands.size());
	for (const auto &input_operand : input_operands)
	{
		inputs.push_back(
			operand_specification::from_descriptor(
				input_operand.get_descriptor()
			)
		);
	}

	boost::container::small_vector<operand_specification, N> result(
		output_count
	);
	op.get_signature().deduce(
		op.get_descriptor(),
		make_span(result.data(), result.size()),
		make_span(inputs.data(), inputs.size())
	);
	return result;
}

/**
 * @brief Describe the outputs a program is to be built for.
 *
 * An output that owns storage is described as it is. One that does not is
 * the contiguous array the inputs call for, in the given memory resource.
 */
template <std::size_t N>
boost::container::small_vector<operand_descriptor, N>
describe_outputs(
	const operation &op,
	span<const array> output_operands,
	span<const const_array_ref> input_operands,
	const memory_resource &resource,
	std::integral_constant<std::size_t, N> small_cap_tag
)
{
	const auto n = output_operands.size();
	const auto all_supplied = std::all_of(
		output_operands.begin(),
		output_operands.end(),
		[] (const array &output_operand)
		{
			return output_operand.get_storage() != nullptr;
		}
	);

	boost::container::small_vector<operand_specification, N> deduced;
	if (!all_supplied)
	{
		deduced = deduce_outputs(op, n, input_operands, small_cap_tag);
	}

	boost::container::small_vector<operand_descriptor, N> result;
	result.reserve(n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const auto &output_operand = output_operands[i];
		if (const auto *storage = output_operand.get_storage())
		{
			result.emplace_back(
				output_operand.get_descriptor(),
				&storage->get_memory_resource()
			);
			continue;
		}

		// A rule whose output type is free leaves it undetermined for a
		// user supplied output to settle. With nothing supplied there is
		// nothing to settle it, and sizing a buffer from an unknown type
		// would allocate whatever get_size() happens to return.
		if (deduced[i].get_data_type() == numerical_type::unknown)
		{
			const auto &descriptor = op.get_descriptor();
			std::ostringstream oss;
			oss << descriptor << ": the data type of output operand "
				<< describe_operand(descriptor, i, true)
				<< " is not determined by the inputs, so it must be "
				<< "supplied as a pre-allocated output.";
			throw std::invalid_argument(oss.str());
		}

		result.emplace_back(
			strided_layout::make_contiguous_layout(
				make_span(deduced[i].get_shape())
			),
			deduced[i].get_data_type(),
			&resource
		);
	}

	REXLIB_ASSERT(result.size() == n);
	return result;
}

/**
 * @brief Give storage to the outputs that do not own any.
 */
void allocate_missing_outputs(
	span<array> output_operands,
	span<const operand_descriptor> descriptors,
	memory_allocator &allocator,
	std::size_t preferred_alignment,
	command_queue &queue
)
{
	const auto n = output_operands.size();
	REXLIB_ASSERT(n == descriptors.size());

	const auto base_alignment =
		std::min(allocator.get_max_alignment(), preferred_alignment);

	for (std::size_t i = 0; i < n; ++i)
	{
		auto &output_operand = output_operands[i];
		const auto &descriptor = descriptors[i].get_array_descriptor();

		if (!output_operand.get_storage())
		{
			const auto size = compute_storage_requirement(descriptor);
			const auto alignment = std::min(
				base_alignment,
				bit_ceil(size)
			);
			command_token pending;
			auto storage =
				allocator.allocate(size, alignment, &queue, pending);
			REXLIB_ASSERT(storage);
			output_operand = array( // Store in output.
				std::make_shared<const array_implementation>(
					array_implementation::make_allocated(
						std::move(storage),
						descriptor
					)
				)
			);
			output_operand.get_access_hazard_tracker()->add(
				std::move(pending),
				write_only
			);
		}

		REXLIB_ASSERT(output_operand.get_descriptor() == descriptor);
	}
}

void validate_input_storage(span<const const_array_ref> operands)
{
	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		if (!operands[i].get_storage())
		{
			std::ostringstream oss;
			oss << "eager_dispatcher::dispatch: Input operand at "
				<< "index " << i << " does not have associated storage.";

			throw std::invalid_argument(oss.str());
		}
	}
}

/**
 * @brief Describe the inputs a program is to be built for. They all own
 * storage.
 */
template <std::size_t N>
boost::container::small_vector<operand_descriptor, N>
describe_inputs(
	span<const const_array_ref> input_operands,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	boost::container::small_vector<operand_descriptor, N> result;
	result.reserve(input_operands.size());
	for (const auto &input_operand : input_operands)
	{
		const auto *storage = input_operand.get_storage();
		REXLIB_ASSERT(storage);
		result.emplace_back(
			input_operand.get_descriptor(),
			&storage->get_memory_resource()
		);
	}
	return result;
}

void validate_arity(
	const operation_arity& user,
	const operation_arity& expected
)
{
	if (user.get_output_count() != expected.get_output_count())
	{
		std::ostringstream oss;
		oss << "Expected " << expected.get_output_count()
			<< " output(s), but " << user.get_output_count() << " provided.";
		throw std::invalid_argument(oss.str());
	}

	if (user.get_input_count() != expected.get_input_count())
	{
		std::ostringstream oss;
		oss << "Expected " << expected.get_input_count()
			<< " input(s), but " << user.get_input_count() << " provided.";
		throw std::invalid_argument(oss.str());
	}
}

} // anonymous namespace

eager_dispatcher::eager_dispatcher(
	std::shared_ptr<const program_service> program_service,
	std::size_t cache_capacity
)
	: m_program_service(std::move(program_service))
	, m_program_cache(cache_capacity)
{
	if (!m_program_service)
	{
		throw std::invalid_argument(
			"program_service cannot be null"
		);
	}
}

eager_dispatcher::~eager_dispatcher() = default;

void eager_dispatcher::dispatch(
	const operation &op,
	span<array> output_operands,
	span<const const_array_ref> input_operands,
	const device_context &device_context
)
{
	using small_output_size_tag =
		std::integral_constant<std::size_t, REXLIB_SMALL_OUTPUT_OPERAND_COUNT>;
	using small_input_size_tag =
		std::integral_constant<std::size_t, REXLIB_SMALL_INPUT_OPERAND_COUNT>;

	const auto &queue = device_context.get_active_queue();
	if (!queue)
	{
		throw std::invalid_argument(
			"Expected a device context with a dereferenceable active queue."
		);
	}

	const auto n_outputs = output_operands.size();
	const auto n_inputs = input_operands.size();
	validate_arity(
		operation_arity(n_outputs, n_inputs),
		op.get_signature().get_arity()
	);

	const auto &allocator = device_context.get_allocator(
		memory_resource_affinity::device
	);
	const auto output_descriptors = describe_outputs(
		op,
		output_operands,
		input_operands,
		allocator->get_memory_resource(),
		small_output_size_tag()
	);
	validate_input_storage(input_operands);
	const auto input_descriptors =
		describe_inputs(input_operands, small_input_size_tag());

	// Rejects the operands, or the operation, before anything is allocated.
	REXLIB_ASSERT(m_program_service);
	auto prog = m_program_service->build(
		op,
		make_span(output_descriptors.data(), n_outputs),
		make_span(input_descriptors.data(), n_inputs),
		*queue,
		&m_program_cache
	);
	REXLIB_ASSERT(prog);

	allocate_missing_outputs(
		output_operands,
		make_span(output_descriptors.data(), n_outputs),
		*allocator,
		device_context.get_device_session()
			->get_properties().get_optimal_data_alignment(),
		*queue
	);

	launch(std::move(prog), output_operands, input_operands, device_context);
}

// Declared in dispatcher.hpp.
std::shared_ptr<dispatcher> make_eager_dispatcher(
	std::shared_ptr<const program_service> program_service
)
{
	return std::make_shared<eager_dispatcher>(
		std::move(program_service),
		REXLIB_DEFAULT_OPERATION_PROGRAM_CACHE_CAPACITY
	);
}

} // namespace rexlib
