// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. The CPU's numerical helpers in value form, written to C++14 and
// naming no backend. Bodies are the CPU's unless a comment says otherwise.

#include "portable.hpp"

#include <cmath>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace portable
{

template <typename... Ts>
struct make_void { using type = void; };

// Structural: any complex type of any backend, by its real() and imag().
template <typename T, typename = void>
struct is_complex_value : std::false_type {};

template <typename T>
struct is_complex_value<
	T,
	typename make_void<
		decltype(std::declval<const T&>().real()),
		decltype(std::declval<const T&>().imag())
	>::type
> : std::true_type {};

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T sum_of(T x, T y) noexcept
{
	return static_cast<T>(x + y);
}

REXLIB_PORTABLE_FUNCTION inline
bool sum_of(bool x, bool y) noexcept
{
	return x || y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T product_of(T x, T y) noexcept
{
	return static_cast<T>(x * y);
}

REXLIB_PORTABLE_FUNCTION inline
bool product_of(bool x, bool y) noexcept
{
	return x && y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
conjugated_product_of(T x, T y) noexcept
{
	return product_of(x, y);
}

// The CPU overloads on std::complex<T> and calls std::conj. Here conj is
// found by argument-dependent lookup alone: a using-declaration of std::conj
// would need <complex>, and only complex types reach this overload.
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
conjugated_product_of(const T &x, const T &y) noexcept
{
	return conj(x) * y;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
floor_div(T x, T y)
{
	return static_cast<T>(x / y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
floor_div(T x, T y)
{
	const auto quotient = static_cast<T>(x / y);
	const auto remainder = static_cast<T>(x % y);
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
T round_half_to_even(T value) noexcept
{
	using std::floor;
	using std::fmod;

	const auto lowered = floor(value);
	const auto fraction = value - lowered;

	if (fraction > T(0.5))
	{
		return lowered + T(1);
	}

	if (fraction < T(0.5))
	{
		return lowered;
	}

	return (fmod(lowered, T(2)) == T(0)) ? lowered : lowered + T(1);
}

REXLIB_PORTABLE_FUNCTION inline
bool sign_of(bool value) noexcept
{
	return value;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
sign_of(T value) noexcept
{
	return static_cast<T>(value > T(0));
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
sign_of(T value) noexcept
{
	const auto positive = static_cast<T>(T(0) < value);
	const auto negative = static_cast<T>(value < T(0));
	return static_cast<T>(positive - negative);
}

// The CPU calls std::isnan qualified.
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_floating_point<T>::value, T>::type
sign_of(T value) noexcept
{
	using std::isnan;
	if (isnan(value))
	{
		return value;
	}

	const auto positive = static_cast<T>(T(0) < value);
	const auto negative = static_cast<T>(value < T(0));
	return positive - negative;
}

// The CPU overloads on std::complex<T> and calls std::abs qualified.
template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
sign_of(const T &value) noexcept
{
	using std::abs;
	const auto magnitude = abs(value);
	if (magnitude == decltype(magnitude)(0))
	{
		return value;
	}

	return value / magnitude;
}

} // namespace portable
} // namespace rexlib
