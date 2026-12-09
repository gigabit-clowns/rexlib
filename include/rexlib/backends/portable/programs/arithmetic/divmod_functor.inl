// SPDX-License-Identifier: GPL-3.0-only

#include "divmod_functor.hpp"

#include "../../numerical/floor_division.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::pair<T, T> divmod_functor::operator()(T x, T y) const noexcept
{
	// Braces compute the quotient first, parentheses in any order.
	return std::pair<T, T>{floor_div(x, y), floor_mod(x, y)};
}

} // namespace portable
} // namespace rexlib
