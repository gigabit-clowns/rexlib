// SPDX-License-Identifier: GPL-3.0-only

#include "placement_assignment.hpp"

#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

placement_assignment::placement_assignment(
	std::vector<output_placement> outputs,
	std::vector<operand_placement> inputs
)
	: m_outputs(std::move(outputs))
	, m_inputs(std::move(inputs))
{
	std::vector<bool> written(m_inputs.size(), false);
	for (const auto &output : m_outputs)
	{
		if (!output.is_on_input())
		{
			continue;
		}

		const auto input = output.get_input();
		if (input >= m_inputs.size())
		{
			throw std::invalid_argument(
				"placement_assignment: Expected an output on an input of "
				"the assignment."
			);
		}
		if (written[input])
		{
			throw std::invalid_argument(
				"placement_assignment: Expected at most one output on an "
				"input."
			);
		}
		if (m_inputs[input].get_layout() == operand_placement::layout::broadcast)
		{
			throw std::invalid_argument(
				"placement_assignment: Expected no output on a broadcast "
				"input."
			);
		}
		written[input] = true;
	}
}

span<const output_placement>
placement_assignment::get_outputs() const noexcept
{
	return make_span(m_outputs);
}

span<const operand_placement>
placement_assignment::get_inputs() const noexcept
{
	return make_span(m_inputs);
}

std::string placement_assignment::describe() const
{
	std::string result = "inputs: ";
	for (std::size_t i = 0; i < m_inputs.size(); ++i)
	{
		result += (i == 0 ? "" : ", ") + m_inputs[i].describe();
	}
	if (m_inputs.empty())
	{
		result += "none";
	}

	result += "; outputs: ";
	for (std::size_t i = 0; i < m_outputs.size(); ++i)
	{
		result += (i == 0 ? "" : ", ") + m_outputs[i].describe();
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
