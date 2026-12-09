// SPDX-License-Identifier: GPL-3.0-only

#include "operation_support.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/memory_allocator.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/operation/operation_signature.hpp>

#include <stdexcept>
#include <vector>

namespace rexlib
{

namespace
{

std::vector<operand_specification> make_specifications(
	span<const const_array_ref> inputs
)
{
	std::vector<operand_specification> result;
	result.reserve(inputs.size());
	for (const auto &input : inputs)
	{
		result.push_back(
			operand_specification::from_descriptor(input.get_descriptor())
		);
	}
	return result;
}

std::vector<operand_specification> resolve_specifications(
	span<const array> outputs,
	span<const operand_specification> deduced,
	bool &has_supplied_output
)
{
	std::vector<operand_specification> result;
	result.reserve(outputs.size());
	for (std::size_t i = 0; i < outputs.size(); ++i)
	{
		if (outputs[i].get_storage())
		{
			result.push_back(
				operand_specification::from_descriptor(
					outputs[i].get_descriptor()
				)
			);
			has_supplied_output = true;
		}
		else
		{
			result.push_back(deduced[i]);
		}
	}
	return result;
}

std::vector<operand_descriptor> make_output_descriptors(
	span<const array> outputs,
	span<const operand_specification> deduced,
	const device_context &device
)
{
	const auto &allocator =
		device.get_allocator(memory_resource_affinity::device);
	const auto *device_memory =
		allocator ? &allocator->get_memory_resource() : nullptr;

	std::vector<operand_descriptor> result;
	result.reserve(outputs.size());
	for (std::size_t i = 0; i < outputs.size(); ++i)
	{
		const auto *storage = outputs[i].get_storage();
		if (storage)
		{
			result.emplace_back(
				outputs[i].get_descriptor(),
				&storage->get_memory_resource()
			);
		}
		else
		{
			result.emplace_back(
				strided_layout::make_contiguous_layout(
					make_span(deduced[i].get_shape())
				),
				deduced[i].get_data_type(),
				device_memory
			);
		}
	}
	return result;
}

std::vector<operand_descriptor> make_input_descriptors(
	span<const const_array_ref> inputs
)
{
	std::vector<operand_descriptor> result;
	result.reserve(inputs.size());
	for (const auto &input : inputs)
	{
		result.push_back(operand_descriptor::from_array(input));
	}
	return result;
}

} // anonymous namespace

operation_support query_operation_support(
	const program_service &programs,
	const operation &operation,
	span<const array> outputs,
	span<const const_array_ref> inputs,
	const device_context &device
)
{
	const auto &signature = operation.get_signature();
	const auto input_specifications = make_specifications(inputs);
	std::vector<operand_specification> deduced(outputs.size());
	try
	{
		signature.deduce(
			operation.get_descriptor(),
			make_span(deduced),
			make_span(input_specifications)
		);

		bool has_supplied_output = false;
		const auto output_specifications = resolve_specifications(
			outputs,
			make_span(deduced),
			has_supplied_output
		);
		for (const auto &specification : output_specifications)
		{
			if (specification.get_data_type() == numerical_type::unknown)
			{
				return operation_support::rejected;
			}
		}

		if (has_supplied_output)
		{
			signature.accept(
				operation.get_descriptor(),
				make_span(output_specifications),
				make_span(input_specifications)
			);
		}
	}
	catch (const std::logic_error &)
	{
		return operation_support::rejected;
	}

	const auto output_descriptors =
		make_output_descriptors(outputs, make_span(deduced), device);
	const auto input_descriptors = make_input_descriptors(inputs);
	const auto supported = programs.is_supported(
		operation,
		make_span(output_descriptors),
		make_span(input_descriptors),
		*device.get_active_queue()
	);

	return supported
		? operation_support::supported
		: operation_support::unsupported;
}

} // namespace rexlib
