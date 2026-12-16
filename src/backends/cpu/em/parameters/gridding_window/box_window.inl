// SPDX-License-Identifier: GPL-3.0-only

#include "box_window.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

inline
std::size_t box_window::get_tap_count() const noexcept
{
	return tap_count;
}

inline
double box_window::get_reach() const noexcept
{
	return 0.5;
}

template <typename T>
inline
void box_window::place(
	const T *coordinates,
	std::int32_t count,
	std::int32_t *first,
	T *weights,
	std::size_t
) const noexcept
{
	const portable::box_window window;
	for (std::int32_t i = 0; i < count; ++i)
	{
		const auto c = coordinates[i];
		first[i] = window.get_first_voxel(c);
		weights[i] = window.get_weight(first[i], 0, c);
	}
}

} // namespace cpu
} // namespace rexlib
