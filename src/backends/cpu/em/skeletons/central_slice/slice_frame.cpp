// SPDX-License-Identifier: GPL-3.0-only

#include "slice_frame.hpp"

#include <cmath>

namespace rexlib
{
namespace cpu
{

slice_frame::slice_frame(
	const volume_frequency &x_row,
	const volume_frequency &y_row,
	double scale
) noexcept
	: m_frame(x_row, y_row, scale)
{
}

const volume_frequency& slice_frame::get_x_step() const noexcept
{
	return m_frame.get_x_step();
}

const volume_frequency& slice_frame::get_y_step() const noexcept
{
	return m_frame.get_y_step();
}

volume_frequency slice_frame::map(double k_x, double k_y) const noexcept
{
	const auto &x_step = m_frame.get_x_step();
	const auto &y_step = m_frame.get_y_step();
	return {{
		k_x * x_step[0] + k_y * y_step[0],
		k_x * x_step[1] + k_y * y_step[1],
		k_x * x_step[2] + k_y * y_step[2]
	}};
}

volume_frequency slice_frame::get_span(double radius) const noexcept
{
	const auto &x_step = m_frame.get_x_step();
	const auto &y_step = m_frame.get_y_step();
	return {{
		radius * std::hypot(x_step[0], y_step[0]),
		radius * std::hypot(x_step[1], y_step[1]),
		radius * std::hypot(x_step[2], y_step[2])
	}};
}

} // namespace cpu
} // namespace rexlib
