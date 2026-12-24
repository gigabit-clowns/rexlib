// SPDX-License-Identifier: GPL-3.0-only

#include "arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::make_unsigned<
	typename std::enable_if<std::is_integral<T>::value, decltype(+T())>::type
>::type
to_wrapping(T x) noexcept
{
	return static_cast<typename std::make_unsigned<decltype(+x)>::type>(x);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
to_wrapping(const T &x) noexcept
{
	return x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sum_of(T x, T y) noexcept
{
	return static_cast<T>(to_wrapping(x) + to_wrapping(y));
}

REXLIB_PORTABLE_FUNCTION inline
bool sum_of(bool x, bool y) noexcept
{
	return x || y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T difference_of(T x, T y) noexcept
{
	return static_cast<T>(to_wrapping(x) - to_wrapping(y));
}

REXLIB_PORTABLE_FUNCTION inline
bool difference_of(bool x, bool y) noexcept
{
	return x != y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T product_of(T x, T y) noexcept
{
	return static_cast<T>(to_wrapping(x) * to_wrapping(y));
}

REXLIB_PORTABLE_FUNCTION inline
bool product_of(bool x, bool y) noexcept
{
	return x && y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
product_of(const T &x, const typename T::value_type &y) noexcept
{
	return T(x.real() * y, x.imag() * y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
conjugated_product_of(T x, T y) noexcept
{
	return product_of(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
conjugated_product_of(const T &x, const T &y) noexcept
{
	return conj(x) * y;
}

} // namespace portable
} // namespace rexlib
