// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/roll/roll_axis_shift.hpp>

namespace rexlib
{
namespace cpu
{

roll_axis_shift::roll_axis_shift(std::size_t axis, std::size_t shift) noexcept
	: m_axis(axis)
	, m_shift(shift)
{
}

std::size_t roll_axis_shift::get_axis() const noexcept
{
	return m_axis;
}

std::size_t roll_axis_shift::get_shift() const noexcept
{
	return m_shift;
}

} // namespace cpu
} // namespace rexlib
