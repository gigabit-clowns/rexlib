// SPDX-License-Identifier: GPL-3.0-only

#include "slice_frame.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
slice_frame::slice_frame(
	const double (&x_row)[3],
	const double (&y_row)[3],
	double scale
) noexcept
	: m_x_step{ x_row[0] * scale, x_row[1] * scale, x_row[2] * scale }
	, m_y_step{ y_row[0] * scale, y_row[1] * scale, y_row[2] * scale }
{
}

REXLIB_PORTABLE_FUNCTION inline
double slice_frame::get_x_step(int axis) const noexcept
{
	return m_x_step[axis];
}

REXLIB_PORTABLE_FUNCTION inline
double slice_frame::get_y_step(int axis) const noexcept
{
	return m_y_step[axis];
}

} // namespace portable
} // namespace rexlib
