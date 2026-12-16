// SPDX-License-Identifier: GPL-3.0-only

#include "triangle_window.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

inline
std::size_t triangle_window::get_tap_count() const noexcept
{
	return tap_count;
}

inline
double triangle_window::get_reach() const noexcept
{
	return 1.0;
}

template <typename T>
inline
void triangle_window::place(
	const T *coordinates,
	std::int32_t count,
	std::int32_t *first,
	T *weights,
	std::size_t weight_stride
) const noexcept
{
	const portable::triangle_window window;
	auto *above = weights + weight_stride;
	for (std::int32_t i = 0; i < count; ++i)
	{
		const auto c = coordinates[i];
		const auto below = window.get_first_voxel(c);
		first[i] = below;
		weights[i] = window.get_weight(below, 0, c);
		above[i] = window.get_weight(below, 1, c);
	}
}

} // namespace cpu
} // namespace rexlib
