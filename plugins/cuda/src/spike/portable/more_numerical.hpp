// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike, E8. The rest of what the arithmetic category needs, in value
// form: enough to give the kernels the bodies the CPU's have.

#include "numerical.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T difference_of(T x, T y) noexcept
{
	return static_cast<T>(x - y);
}

REXLIB_PORTABLE_FUNCTION inline
bool difference_of(bool x, bool y) noexcept
{
	return x != y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T negation_of(T x) noexcept
{
	return static_cast<T>(-x);
}

REXLIB_PORTABLE_FUNCTION inline
bool negation_of(bool x) noexcept
{
	return !x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T to_divisor_sign(T remainder, T divisor)
{
	return (remainder != T(0) && (remainder < T(0)) != (divisor < T(0)))
		? static_cast<T>(remainder + divisor)
		: remainder;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_mod(T x, T y)
{
	return static_cast<T>(x % y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_mod(T x, T y)
{
	return to_divisor_sign(static_cast<T>(x % y), y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_mod(T x, T y)
{
	using std::fmod;
	return to_divisor_sign(fmod(x, y), y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_unsigned<T>::value, T>::type
magnitude_of(T x) noexcept
{
	return x;
}

// A complex value gives its modulus, converted back to the complex type so
// that the kernel keeps one element type.
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_unsigned<T>::value, T>::type
magnitude_of(T x) noexcept
{
	using std::abs;
	return static_cast<T>(abs(x));
}

} // namespace portable
} // namespace rexlib
