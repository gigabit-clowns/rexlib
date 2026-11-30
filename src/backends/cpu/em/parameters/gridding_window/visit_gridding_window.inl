// SPDX-License-Identifier: GPL-3.0-only

#include "visit_gridding_window.hpp"

#include <rexlib/em/ops/parameters/gridding_profile.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename T, typename Visitor>
inline
auto visit_gridding_window(
	const em::gridding_window &window,
	Visitor &&visitor
) -> decltype(std::forward<Visitor>(visitor)(box_window()))
{
	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return std::forward<Visitor>(visitor)(box_window());
	case em::gridding_profile::triangle:
		return std::forward<Visitor>(visitor)(triangle_window());
	case em::gridding_profile::kaiser_bessel:
		break;
	}

	return std::forward<Visitor>(visitor)(
		kaiser_bessel_window<T>(
			window.get_half_width(),
			window.get_shape()
		)
	);
}

} // namespace cpu
} // namespace rexlib
