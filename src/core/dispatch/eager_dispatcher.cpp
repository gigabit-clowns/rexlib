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

#include <core/logger.hpp>
#include <core/config.hpp>
#include <core/hardware/memory_allocator_table.hpp>
#include <core/ndarray/array_implementation.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

template <std::size_t N>
boost::container::small_vector<array_descriptor, N>
extract_input_descriptors(
	span<const const_array_ref> input_operands,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	boost::container::small_vector<array_descriptor, N> result;
	result.reserve(input_operands.size());
	for (const auto &input_operand : input_operands)
	{
		result.push_back(input_operand.get_descriptor());
	}
	return result;
}
template <std::size_t N>
boost::container::small_vector<operand_specification, N>
make_specifications(
	span<const array_descriptor> descriptors,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	boost::container::small_vector<operand_specification, N> result;
	result.reserve(descriptors.size());
	for (const auto &descriptor : descriptors)
	{
		result.push_back(operand_specification::from_descriptor(descriptor));
	}
	return result;
}

template <std::size_t N>
boost::container::small_vector<array_descriptor, N>
resolve_output_descriptors(
	const operation_descriptor &descriptor,
	span<const array> output_operands,
	span<const operand_specification> canonical_outputs,
	bool &needs_acceptance,
	std::integral_constant<std::size_t, N> /*small_cap_tag*/
)
{
	const auto n = output_operands.size();
	REXLIB_ASSERT(canonical_outputs.size() == n);

	boost::container::small_vector<array_descriptor, N> result;
	result.reserve(n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const auto &output_operand = output_operands[i];

		if (output_operand.get_storage())
		{
			result.push_back(output_operand.get_descriptor());
			needs_acceptance = true;
		}
		else
		{
			const auto &canonical_output = canonical_outputs[i];

			// A rule whose output type is free leaves it undetermined for a
			// user supplied output to settle. With nothing supplied there is
			// nothing to settle it, and sizing a buffer from an unknown type
			// would allocate whatever get_size() happens to return.
			if (canonical_output.get_data_type() == numerical_type::unknown)
			{
				std::ostringstream oss;
				oss << descriptor << ": the data type of output operand "
					<< describe_operand(descriptor, i, true)
					<< " is not determined by the inputs, so it must be "
					<< "supplied as a pre-allocated output.";
				throw std::invalid_argument(oss.str());
			}

			result.emplace_back(
				strided_layout::make_contiguous_layout(
					make_span(canonical_output.get_shape())
				),
				canonical_output.get_data_type()
			);
		}
	}

	REXLIB_ASSERT(result.size() == n);
	return result;
}

void resolve_output_storage(
	span<array> output_operands,
	span<const array_descriptor> descriptors,
	const device_context &device_context,
	command_queue &queue
)
{
	const auto n = output_operands.size();
	REXLIB_ASSERT(n == descriptors.size());

	const auto &session = device_context.get_device_session();
	const auto &allocator = device_context.get_allocator(
		memory_resource_affinity::device
	);
	const auto &properties = session->get_properties();
	const auto max_alignment = allocator->get_max_alignment();
	const auto preferred_alignment = properties.get_optimal_data_alignment();
	const auto base_alignment = std::min(max_alignment, preferred_alignment);

	for (std::size_t i = 0; i < n; ++i)
	{
		auto &output_operand = output_operands[i];
		const auto &descriptor = descriptors[i];

		if (!output_operand.get_storage())
		{
			const auto size = compute_storage_requirement(descriptor);
			const auto alignment = std::min(
				base_alignment,
				bit_ceil(size)
			);
			command_token pending;
			auto storage =
				allocator->allocate(size, alignment, &queue, pending);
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

template <typename Operand, std::size_t N>
boost::container::small_vector<operand_descriptor, N>
make_operand_descriptors(
	boost::container::small_vector<array_descriptor, N> &&descriptors,
	span<Operand> operands
)
{
	const auto n = descriptors.size();
	REXLIB_ASSERT(n == operands.size());

	boost::container::small_vector<operand_descriptor, N> result(n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const auto *storage = operands[i].get_storage();
		REXLIB_ASSERT(storage);
		result[i] = operand_descriptor(
			std::move(descriptors[i]), // Steal descriptors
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

	auto input_descriptors = extract_input_descriptors(
		input_operands,
		small_input_size_tag()
	);
	const auto inputs = make_specifications(
		make_span(input_descriptors.data(), n_inputs),
		small_input_size_tag()
	);

	const auto &signature = op.get_signature();
	const auto &descriptor = op.get_descriptor();

	boost::container::small_vector<
		operand_specification,
		REXLIB_SMALL_OUTPUT_OPERAND_COUNT
	> canonical_outputs(n_outputs);
	signature.deduce(
		descriptor,
		make_span(canonical_outputs.data(), n_outputs),
		make_span(inputs.data(), n_inputs)
	);

	bool needs_acceptance = false;
	auto output_descriptors = resolve_output_descriptors(
		descriptor,
		output_operands,
		make_span(canonical_outputs.data(), n_outputs),
		needs_acceptance,
		small_output_size_tag()
	);

	if (needs_acceptance)
	{
		const auto outputs = make_specifications(
			make_span(output_descriptors.data(), n_outputs),
			small_output_size_tag()
		);
		signature.accept(
			descriptor,
			make_span(outputs.data(), n_outputs),
			make_span(inputs.data(), n_inputs)
		);
	}

	validate_input_storage(input_operands);
	resolve_output_storage(
		output_operands,
		make_span(output_descriptors.data(), n_outputs),
		device_context,
		*queue
	);

	const auto output_operand_descriptors = make_operand_descriptors(
		std::move(output_descriptors), // No longer needed.
		span<const array>(output_operands)
	);
	const auto input_operand_descriptors = make_operand_descriptors(
		std::move(input_descriptors),  // No longer needed.
		input_operands
	);

	REXLIB_ASSERT(m_program_service);
	auto prog = m_program_service->build(
		op,
		make_span(output_operand_descriptors.data(), n_outputs),
		make_span(input_operand_descriptors.data(), n_inputs),
		*queue,
		&m_program_cache
	);
	REXLIB_ASSERT(prog);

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
