// SPDX-License-Identifier: GPL-3.0-only

#include "stored_voxel.hpp"

namespace rexlib
{
namespace portable
{

namespace detail
{

REXLIB_PORTABLE_FUNCTION inline
std::int32_t wrap_frequency(std::int32_t g, std::int32_t extent) noexcept
{
	return g < 0 ? g + extent : g;
}

} // namespace detail

REXLIB_PORTABLE_FUNCTION inline
stored_voxel find_stored_voxel(
	std::int32_t extent,
	std::int32_t g_x,
	std::int32_t g_y,
	std::int32_t g_z
) noexcept
{
	const auto half = extent / 2;
	if (
		g_x < -half || g_x > half ||
		g_y < -half || g_y > half ||
		g_z < -half || g_z > half
	)
	{
		return stored_voxel{ false, false, 0, 0, 0 };
	}

	if (g_x >= 0)
	{
		return stored_voxel{
			true, false, g_x, detail::wrap_frequency(g_y, extent),
			detail::wrap_frequency(g_z, extent)
		};
	}

	if (extent % 2 == 0 && g_x == -half)
	{
		return stored_voxel{
			true, false, half, detail::wrap_frequency(g_y, extent),
			detail::wrap_frequency(g_z, extent)
		};
	}

	return stored_voxel{
		true, true, -g_x, detail::wrap_frequency(-g_y, extent),
		detail::wrap_frequency(-g_z, extent)
	};
}

} // namespace portable
} // namespace rexlib
