// SPDX-License-Identifier: GPL-3.0-only

#include "abs_functor.hpp"

#include <cmath>
#include <cstdlib>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_unsigned<T>::value, T>::type
abs_functor::operator()(T x) const noexcept
{
	return x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	!std::is_unsigned<T>::value && !is_complex_value<T>::value,
	T
>::type
abs_functor::operator()(T x) const noexcept
{
	using std::abs;
	return static_cast<T>(abs(x));
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	is_complex_value<T>::value,
	typename T::value_type
>::type
abs_functor::operator()(const T &x) const noexcept
{
	using std::abs;
	return abs(x);
}

} // namespace portable
} // namespace rexlib
