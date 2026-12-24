// SPDX-License-Identifier: GPL-3.0-only

#include "multiply_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T multiply_functor::operator()(T x, T y) const noexcept
{
	return product_of(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
multiply_functor::operator()(
	const T &x,
	const typename T::value_type &y
) const noexcept
{
	return product_of(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
multiply_functor::operator()(
	const typename T::value_type &x,
	const T &y
) const noexcept
{
	return product_of(y, x);
}

} // namespace portable
} // namespace rexlib
