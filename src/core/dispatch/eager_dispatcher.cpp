// SPDX-License-Identifier: GPL-3.0-only

#include "eager_dispatcher.hpp"

#include <rexlib/core/binary/bit.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/output_placement.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/command.hpp>
#include <rexlib/core/hardware/command_queue.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_properties.hpp>
#include <rexlib/core/hardware/device_session.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/hardware/program_scratch_requirement.hpp>
#include <rexlib/core/ndarray/access_hazard_tracker.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>

#include <core/logger.hpp>
#include <core/config.hpp>
#include <core/hardware/memory_allocator_table.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <boost/container/small_vector.hpp>

namespace rexlib
{

namespace
{

using output_descriptors_type = boost::container::small_vector<
	operand_descriptor,
	REXLIB_SMALL_OUTPUT_OPERAND_COUNT
>;
using supplied_outputs_type = boost::container::small_vector<
	const operand_descriptor*,
	REXLIB_SMALL_OUTPUT_OPERAND_COUNT
>;
using input_descriptors_type = boost::container::small_vector<
	operand_descriptor,
	REXLIB_SMALL_INPUT_OPERAND_COUNT
>;

input_descriptors_type make_input_descriptors(
	span<const const_array_ref> input_operands,
	span<const std::shared_ptr<const buffer>> storages
)
{
	const auto n = input_operands.size();
	REXLIB_ASSERT(n == storages.size());

	input_descriptors_type result;
	result.reserve(n);
	for (std::size_t i = 0; i < n; ++i)
	{
		REXLIB_ASSERT(storages[i]);
		result.emplace_back(
			input_operands[i].get_descriptor(),
			&storages[i]->get_memory_resource()
		);
	}
	return result;
}

// The descriptor of every output the caller supplied with its storage, and
// a pointer to it per output, null for those the signature is to deduce.
void collect_supplied_outputs(
	span<const array> output_operands,
	output_descriptors_type &descriptors,
	supplied_outputs_type &supplied
)
{
	const auto n = output_operands.size();
	descriptors.reserve(n); // So that the pointers taken below stay valid.
	supplied.reserve(n);
	for (const auto &output_operand : output_operands)
	{
		const auto *storage = output_operand.get_storage();
		if (storage)
		{
			descriptors.emplace_back(
				output_operand.get_descriptor(),
				&storage->get_memory_resource()
			);
			supplied.push_back(&descriptors.back());
		}
		else
		{
			supplied.push_back(nullptr);
		}
	}
}

// A deduced output is contiguous, in the memory of the allocator its storage
// comes from.
class contiguous_output_placement final
	: public output_placement
{
public:
	explicit contiguous_output_placement(
		const memory_resource &resource
	) noexcept
		: m_resource(&resource)
	{
	}

	operand_descriptor place(
		std::size_t,
		const operand_specification &specification
	) const override
	{
		return operand_descriptor(
			strided_layout::make_contiguous_layout(
				make_span(specification.get_shape())
			),
			specification.get_data_type(),
			m_resource
		);
	}

private:
	const memory_resource *m_resource;
};

std::vector<std::shared_ptr<buffer>> resolve_output_storage(
	span<array> output_operands,
	span<const operand_descriptor> descriptors,
	memory_allocator &allocator,
	const device_context &device_context,
	command_queue &queue
)
{
	const auto n = output_operands.size();
	REXLIB_ASSERT(n == descriptors.size());

	std::vector<std::shared_ptr<buffer>> result;
	result.reserve(n);

	const auto &session = device_context.get_device_session();
	const auto &properties = session->get_properties();
	const auto max_alignment = allocator.get_max_alignment();
	const auto preferred_alignment = properties.get_optimal_data_alignment();
	const auto base_alignment = std::min(max_alignment, preferred_alignment);

	for (std::size_t i = 0; i < n; ++i)
	{
		auto &output_operand = output_operands[i];
		const auto &descriptor = descriptors[i].get_array_descriptor();

		auto storage = output_operand.share_storage();
		if (!storage)
		{
			const auto size = compute_storage_requirement(descriptor);
			const auto alignment = std::min(
				base_alignment,
				bit_ceil(size)
			);
			command_token pending;
			storage = allocator.allocate(size, alignment, &queue, pending);
			output_operand = array(storage, descriptor); // Store in output.
			output_operand.get_access_hazard_tracker()->add(
				std::move(pending),
				write_only
			);
		}

		REXLIB_ASSERT(storage);
		REXLIB_ASSERT(output_operand.get_descriptor() == descriptor);
		// The program was built for this memory.
		REXLIB_ASSERT(
			&storage->get_memory_resource() ==
			descriptors[i].get_memory_resource()
		);
		result.push_back(std::move(storage));
	}

	return result;
}

std::vector<std::shared_ptr<const buffer>> extract_input_storage(
	span<const const_array_ref> operands
)
{
	std::vector<std::shared_ptr<const buffer>> result(operands.size());

	for (std::size_t i = 0; i < operands.size(); ++i)
	{
		result[i] = operands[i].share_storage();
		if (!result[i])
		{
			std::ostringstream oss;
			oss << "eager_dispatcher::dispatch: Input operand at "
				<< "index " << i << " does not have associated storage.";

			throw std::invalid_argument(oss.str());
		}
	}

	return result;
}

std::vector<std::shared_ptr<buffer>> allocate_scratch(
	span<const program_scratch_requirement> requirements,
	const device_context &device_context,
	command_queue &queue,
	std::vector<command_token> &dependencies
)
{
	std::vector<std::shared_ptr<buffer>> result(requirements.size());

	for (std::size_t i = 0; i < requirements.size(); ++i)
	{
		const auto &requirement = requirements[i];
		const auto size = requirement.get_size();
		const auto alignment = requirement.get_alignment();
		const auto affinity = requirement.get_affinity();
		const auto &allocator = device_context.get_allocator(affinity);

		command_token pending;
		result[i] = allocator->allocate(size, alignment, &queue, pending);
		if (!pending.is_empty())
		{
			dependencies.push_back(std::move(pending));
		}
	}

	return result;
}

std::vector<command_token> collect_dependencies(
	span<const array> output_operands,
	span<const const_array_ref> input_operands
)
{
	std::vector<command_token> result;

	for (const auto &input_operand : input_operands)
	{
		const auto *tracker = input_operand.get_access_hazard_tracker();
		REXLIB_ASSERT(tracker);
		tracker->collect(read_only, result);
	}

	for (const auto &output_operand : output_operands)
	{
		const auto *tracker = output_operand.get_access_hazard_tracker();
		REXLIB_ASSERT(tracker);
		tracker->collect(read_write, result);
	}

	return result;
}

void track_accesses(
	const command_token &token,
	span<const array> output_operands,
	span<const const_array_ref> input_operands
)
{
	for (const auto &input_operand : input_operands)
	{
		input_operand.get_access_hazard_tracker()->add(token, read_only);
	}

	// Recorded last: an operand that is also an input ends up written.
	for (const auto &output_operand : output_operands)
	{
		output_operand.get_access_hazard_tracker()->add(token, write_only);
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
	const auto &queue = device_context.get_active_queue();
	if (!queue)
	{
		throw std::invalid_argument(
			"Expected a device context with a dereferenceable active queue."
		);
	}

	auto input_storages = extract_input_storage(input_operands);
	const auto input_descriptors = make_input_descriptors(
		input_operands,
		make_span(input_storages.data(), input_storages.size())
	);

	output_descriptors_type supplied_descriptors;
	supplied_outputs_type supplied_outputs;
	collect_supplied_outputs(
		span<const array>(output_operands.data(), output_operands.size()),
		supplied_descriptors,
		supplied_outputs
	);

	const auto &allocator = device_context.get_allocator(
		memory_resource_affinity::device
	);
	REXLIB_ASSERT(allocator);

	// The signature runs once, in build: it deduces the outputs that were
	// not supplied and decides on those that were. The program is built
	// before any output is allocated, so that neither a rejection nor a
	// missing program leaves the caller's outputs changed.
	const contiguous_output_placement placement(
		allocator->get_memory_resource()
	);
	output_descriptors_type output_descriptors(output_operands.size());
	REXLIB_ASSERT(m_program_service);
	auto prog = m_program_service->build(
		op,
		make_span(supplied_outputs.data(), supplied_outputs.size()),
		make_span(input_descriptors.data(), input_descriptors.size()),
		placement,
		make_span(output_descriptors.data(), output_descriptors.size()),
		*queue,
		&m_program_cache
	);
	REXLIB_ASSERT(prog);

	auto output_storages = resolve_output_storage(
		output_operands,
		make_span(output_descriptors.data(), output_descriptors.size()),
		*allocator,
		device_context,
		*queue
	);

	auto dependencies = collect_dependencies(output_operands, input_operands);
	auto scratch = allocate_scratch(
		prog->get_scratch_requirements(),
		device_context,
		*queue,
		dependencies
	);

	command cmd(std::move(prog));
	cmd.bind_outputs(std::move(output_storages))
		.bind_inputs(std::move(input_storages))
		.bind_scratch(std::move(scratch))
		.bind_dependencies(std::move(dependencies));

	const auto token = queue->submit(std::move(cmd));
	track_accesses(token, output_operands, input_operands);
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
