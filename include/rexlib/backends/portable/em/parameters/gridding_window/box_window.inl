// SPDX-License-Identifier: GPL-3.0-only

#include "box_window.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION constexpr
std::int32_t box_window::get_tap_count() noexcept
{
	return 1;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::int32_t box_window::get_first_voxel(T coordinate) const noexcept
{
	// Truncating c + 1/2 or c - 1/2 rounds halves away from 0.
	const auto half = coordinate < T(0) ? T(-0.5) : T(0.5);
	return static_cast<std::int32_t>(coordinate + half);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T box_window::get_weight(
	std::int32_t /*first*/,
	std::int32_t /*tap*/,
	T /*coordinate*/
) const noexcept
{
	return T(1);
}

} // namespace portable
} // namespace rexlib
