// SPDX-License-Identifier: GPL-3.0-only

#include "placement_assignment.hpp"

#include <utility>

namespace rexlib
{
namespace cuda
{

placement_assignment::placement_assignment(
	std::vector<std::optional<operand_placement>> outputs,
	std::vector<operand_placement> inputs
)
	: m_outputs(std::move(outputs))
	, m_inputs(std::move(inputs))
{
}

span<const std::optional<operand_placement>>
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
		result += i == 0 ? "" : ", ";
		result += m_outputs[i] ?
			m_outputs[i]->describe() :
			std::string("allocated by the library");
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
