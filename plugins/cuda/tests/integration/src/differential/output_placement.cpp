// SPDX-License-Identifier: GPL-3.0-only

#include "output_placement.hpp"

namespace rexlib
{
namespace cuda
{

output_placement output_placement::make_allocated() noexcept
{
	return output_placement(std::nullopt, std::nullopt);
}

output_placement output_placement::make_placed(
	const operand_placement &placement
) noexcept
{
	return output_placement(placement, std::nullopt);
}

output_placement output_placement::make_on_input(std::size_t input) noexcept
{
	return output_placement(std::nullopt, input);
}

bool output_placement::is_allocated() const noexcept
{
	return !m_placement && !m_input;
}

bool output_placement::is_on_input() const noexcept
{
	return m_input.has_value();
}

const operand_placement& output_placement::get_placement() const noexcept
{
	return *m_placement;
}

std::size_t output_placement::get_input() const noexcept
{
	return *m_input;
}

std::string output_placement::describe() const
{
	if (m_input)
	{
		return "on input " + std::to_string(*m_input);
	}

	return m_placement ?
		m_placement->describe() :
		std::string("allocated by the library");
}

output_placement::output_placement(
	std::optional<operand_placement> placement,
	std::optional<std::size_t> input
) noexcept
	: m_placement(placement)
	, m_input(input)
{
}

} // namespace cuda
} // namespace rexlib
