// SPDX-License-Identifier: GPL-3.0-only

#include "triangle_window.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION constexpr
std::int32_t triangle_window::get_tap_count() noexcept
{
	return 2;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::int32_t triangle_window::get_first_voxel(T coordinate) const noexcept
{
	// The floor, taken by truncation and corrected below 0.
	const auto truncated = static_cast<std::int32_t>(coordinate);
	return truncated - (coordinate < static_cast<T>(truncated) ? 1 : 0);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T triangle_window::get_weight(
	std::int32_t first,
	std::int32_t tap,
	T coordinate
) const noexcept
{
	const auto fraction = coordinate - static_cast<T>(first);
	return tap == 0 ? T(1) - fraction : fraction;
}

} // namespace portable
} // namespace rexlib
