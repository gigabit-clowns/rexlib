// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/core_contraction.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor.hpp>

#include <algorithm>
#include <stdexcept>

namespace rexlib
{

namespace
{

/// The extent variable of every axis of a core.
std::vector<std::size_t> list_variables(const core_dimensions_descriptor &core)
{
	if (core.has_run())
	{
		throw std::invalid_argument(
			"core_contraction: A core has a run of axes."
		);
	}

	std::vector<std::size_t> variables;
	for (const auto &slot : core.get_slots())
	{
		variables.push_back(slot.get_pivot_index());
	}
	return variables;
}

/// Where a variable lies in a list of them, or the size of the list.
std::size_t find_variable(
	const std::vector<std::size_t> &variables,
	std::size_t variable
)
{
	return static_cast<std::size_t>(
		std::find(variables.begin(), variables.end(), variable) -
		variables.begin()
	);
}

} // anonymous namespace

core_contraction::core_contraction(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	const shape_rule_descriptor &rule
)
{
	const auto input_cores = rule.get_input_cores();
	const auto output_cores = rule.get_output_cores();
	if (output_descriptors.size() != 1 || output_cores.size() != 1)
	{
		throw std::invalid_argument(
			"core_contraction: A contraction has one output."
		);
	}
	if (input_descriptors.size() != input_cores.size())
	{
		throw std::invalid_argument(
			"core_contraction: The inputs are not as many as their cores."
		);
	}
	if (rule.get_placement() != core_placement::trailing)
	{
		throw std::invalid_argument(
			"core_contraction: The cores are not on the trailing axes."
		);
	}

	const auto output_variables = list_variables(output_cores[0]);
	const auto output_rank = output_descriptors[0].get_layout().get_rank();
	if (output_rank < output_variables.size())
	{
		throw std::invalid_argument(
			"core_contraction: The output has fewer axes than its core."
		);
	}
	const auto batch_rank = output_rank - output_variables.size();

	std::vector<std::vector<std::size_t>> variables;
	std::vector<std::size_t> contracted;
	for (const auto &core : input_cores)
	{
		variables.push_back(list_variables(core));
		for (const auto variable : variables.back())
		{
			if (find_variable(output_variables, variable) ==
					output_variables.size() &&
				find_variable(contracted, variable) == contracted.size())
			{
				contracted.push_back(variable);
			}
		}
	}

	// The variable of every axis of the space after the batch axes.
	std::vector<std::size_t> space_variables = output_variables;
	space_variables.insert(
		space_variables.end(),
		contracted.begin(),
		contracted.end()
	);
	const auto space_rank = batch_rank + space_variables.size();

	std::vector<std::size_t> input_extents;
	std::vector<std::ptrdiff_t> input_strides;
	for (std::size_t input = 0; input < input_descriptors.size(); ++input)
	{
		const auto &descriptor = input_descriptors[input];
		const auto &layout = descriptor.get_layout();
		const auto &core_variables = variables[input];
		const auto rank = layout.get_rank();
		if (rank < core_variables.size())
		{
			throw std::invalid_argument(
				"core_contraction: An input has fewer axes than its core."
			);
		}
		const auto input_batch_rank = rank - core_variables.size();
		if (input_batch_rank > batch_rank)
		{
			throw std::invalid_argument(
				"core_contraction: An input has more batch axes than the "
				"output."
			);
		}
		layout.get_extents(input_extents);
		layout.get_strides(input_strides);

		std::vector<std::size_t> extents(space_rank, 1);
		std::vector<std::ptrdiff_t> strides(space_rank, 0);
		const auto lead = batch_rank - input_batch_rank;
		for (std::size_t axis = 0; axis < input_batch_rank; ++axis)
		{
			extents[lead + axis] = input_extents[axis];
			strides[lead + axis] = input_strides[axis];
		}
		for (std::size_t axis = 0; axis < core_variables.size(); ++axis)
		{
			const auto position = batch_rank +
				find_variable(space_variables, core_variables[axis]);
			extents[position] = input_extents[input_batch_rank + axis];
			strides[position] = input_strides[input_batch_rank + axis];
		}

		m_inputs.emplace_back(
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(strides),
				layout.get_offset()
			),
			descriptor.get_data_type(),
			descriptor.get_memory_resource()
		);
	}

	for (std::size_t axis = output_rank; axis < space_rank; ++axis)
	{
		m_axes.push_back(axis);
	}
}

span<const operand_descriptor> core_contraction::get_inputs() const noexcept
{
	return span<const operand_descriptor>(m_inputs.data(), m_inputs.size());
}

span<const std::size_t> core_contraction::get_axes() const noexcept
{
	return span<const std::size_t>(m_axes.data(), m_axes.size());
}

} // namespace rexlib
