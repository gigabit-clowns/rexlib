// SPDX-License-Identifier: GPL-3.0-only

#include "slice_frame.hpp"

#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp>

#include <cmath>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

slice_frame::slice_frame(
	const volume_frequency &x_row,
	const volume_frequency &y_row,
	double scale
) noexcept
{
	const double x[3] = { x_row[0], x_row[1], x_row[2] };
	const double y[3] = { y_row[0], y_row[1], y_row[2] };
	const portable::slice_frame frame(x, y, scale);
	for (int axis = 0; axis < 3; ++axis)
	{
		m_x_step[static_cast<std::size_t>(axis)] = frame.get_x_step(axis);
		m_y_step[static_cast<std::size_t>(axis)] = frame.get_y_step(axis);
	}
}

const volume_frequency& slice_frame::get_x_step() const noexcept
{
	return m_x_step;
}

const volume_frequency& slice_frame::get_y_step() const noexcept
{
	return m_y_step;
}

volume_frequency slice_frame::map(double k_x, double k_y) const noexcept
{
	return {{
		k_x * m_x_step[0] + k_y * m_y_step[0],
		k_x * m_x_step[1] + k_y * m_y_step[1],
		k_x * m_x_step[2] + k_y * m_y_step[2]
	}};
}

volume_frequency slice_frame::get_span(double radius) const noexcept
{
	return {{
		radius * std::hypot(m_x_step[0], m_y_step[0]),
		radius * std::hypot(m_x_step[1], m_y_step[1]),
		radius * std::hypot(m_x_step[2], m_y_step[2])
	}};
}

} // namespace cpu
} // namespace rexlib
