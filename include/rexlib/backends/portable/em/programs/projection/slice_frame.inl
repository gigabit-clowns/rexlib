// SPDX-License-Identifier: GPL-3.0-only

#include "slice_frame.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
slice_frame::slice_frame(
	const std::array<double, 3> &x_row,
	const std::array<double, 3> &y_row,
	double scale
) noexcept
	: m_x_step{{ x_row[0] * scale, x_row[1] * scale, x_row[2] * scale }}
	, m_y_step{{ y_row[0] * scale, y_row[1] * scale, y_row[2] * scale }}
{
}

REXLIB_PORTABLE_FUNCTION inline
const std::array<double, 3>& slice_frame::get_x_step() const noexcept
{
	return m_x_step;
}

REXLIB_PORTABLE_FUNCTION inline
const std::array<double, 3>& slice_frame::get_y_step() const noexcept
{
	return m_y_step;
}

} // namespace portable
} // namespace rexlib
