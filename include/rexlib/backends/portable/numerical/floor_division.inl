// SPDX-License-Identifier: GPL-3.0-only

#include "floor_division.hpp"

#include "truncated_division.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_div(T x, T y)
{
	return truncated_div(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_div(T x, T y)
{
	const auto quotient = truncated_div(x, y);
	const auto remainder = truncated_mod(x, y);

	// The truncated quotient is one too large exactly when the division
	// was inexact and the operands disagree in sign.
	return (remainder != T(0) && (x < T(0)) != (y < T(0)))
		? static_cast<T>(quotient - T(1))
		: quotient;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_div(T x, T y)
{
	using std::floor;
	return floor(x / y);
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
	return truncated_mod(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_mod(T x, T y)
{
	return to_divisor_sign(truncated_mod(x, y), y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
floor_mod(T x, T y)
{
	using std::fmod;
	return to_divisor_sign(fmod(x, y), y);
}

} // namespace portable
} // namespace rexlib
