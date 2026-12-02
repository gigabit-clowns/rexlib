// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

#include <stdexcept>

namespace rexlib
{
namespace em
{

namespace
{

std::size_t check_grid_extent(std::size_t grid_extent)
{
	if (grid_extent == 0)
	{
		throw std::invalid_argument(
			"The grid extent of a gridding correction must be positive."
		);
	}

	return grid_extent;
}

} // anonymous namespace

correct_gridding_3d_operation::correct_gridding_3d_operation(
	const gridding_window &window,
	std::size_t grid_extent
)
	: m_window(window)
	, m_grid_extent(check_grid_extent(grid_extent))
{
}

const gridding_window&
correct_gridding_3d_operation::get_window() const noexcept
{
	return m_window;
}

std::size_t correct_gridding_3d_operation::get_grid_extent() const noexcept
{
	return m_grid_extent;
}

} // namespace em
} // namespace rexlib
