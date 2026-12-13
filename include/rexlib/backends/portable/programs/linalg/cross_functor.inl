// SPDX-License-Identifier: GPL-3.0-only

#include "cross_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::array<T, 3> cross_functor::operator()(
	const std::array<T, 3> &left,
	const std::array<T, 3> &right
) const noexcept
{
	return {{
		difference_of(
			product_of(left[1], right[2]),
			product_of(left[2], right[1])
		),
		difference_of(
			product_of(left[2], right[0]),
			product_of(left[0], right[2])
		),
		difference_of(
			product_of(left[0], right[1]),
			product_of(left[1], right[0])
		),
	}};
}

} // namespace portable
} // namespace rexlib
