// SPDX-License-Identifier: GPL-3.0-only

#include "dispatch_extent.hpp"

#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename F>
inline
auto dispatch_extent(std::size_t extent, F &&f)
{
	switch (extent)
	{
		case 1: return std::forward<F>(f)(std::integral_constant<int, 1>{});
		case 2: return std::forward<F>(f)(std::integral_constant<int, 2>{});
		case 3: return std::forward<F>(f)(std::integral_constant<int, 3>{});
		case 4: return std::forward<F>(f)(std::integral_constant<int, 4>{});
		default: return std::forward<F>(f)(extent);
	}
}

} // namespace cpu
} // namespace rexlib
