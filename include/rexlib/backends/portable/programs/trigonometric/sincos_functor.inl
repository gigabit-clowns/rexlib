// SPDX-License-Identifier: GPL-3.0-only

#include "sincos_functor.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::pair<T, T> sincos_functor::operator()(T x) const noexcept
{
	using std::cos;
	using std::sin;
	// Braces compute the sine first, parentheses in any order.
	return std::pair<T, T>{sin(x), cos(x)};
}

} // namespace portable
} // namespace rexlib
