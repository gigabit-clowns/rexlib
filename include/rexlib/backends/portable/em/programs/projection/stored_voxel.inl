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

/**
 * @brief Write the frequencies of an index along y or z: i, i - N, or both.
 *
 * Both entries are written, by selects, so that a kernel keeps them in
 * registers: an entry indexed by a count would go to its stack.
 *
 * @return std::int32_t How many of them are frequencies of the index.
 */
REXLIB_PORTABLE_FUNCTION inline
std::int32_t unwrap_index(
	std::int32_t index,
	std::int32_t extent,
	std::array<std::int32_t, 2> &frequencies
) noexcept
{
	const auto half = extent / 2;
	const bool low = index <= half;
	const bool high = index >= extent - half;
	frequencies[0] = low ? index : index - extent;
	frequencies[1] = index - extent;
	return static_cast<std::int32_t>(low) + static_cast<std::int32_t>(high);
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

REXLIB_PORTABLE_FUNCTION inline
voxel_aliases find_voxel_aliases(
	std::int32_t extent,
	std::int32_t x,
	std::int32_t y,
	std::int32_t z
) noexcept
{
	voxel_aliases result{};
	result.x[0] = x;
	result.x[1] = -x;
	result.x_count = extent % 2 == 0 && x == extent / 2 ? 2 : 1;
	result.y_count = detail::unwrap_index(y, extent, result.y);
	result.z_count = detail::unwrap_index(z, extent, result.z);
	return result;
}

} // namespace portable
} // namespace rexlib
