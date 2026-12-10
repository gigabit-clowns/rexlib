// SPDX-License-Identifier: GPL-3.0-only

#include "negate_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_integral<T>::value, T>::type
negate_functor::operator()(T x) const noexcept
{
	return difference_of(T(0), x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
negate_functor::operator()(T x) const noexcept
{
	return -x;
}

} // namespace portable
} // namespace rexlib
