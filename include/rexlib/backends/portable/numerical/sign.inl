// SPDX-License-Identifier: GPL-3.0-only

#include "sign.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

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

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
sign_of(const T &value) noexcept
{
	using std::abs;
	const auto magnitude = abs(value);
	if (magnitude == typename T::value_type(0))
	{
		return value;
	}

	return value / magnitude;
}

} // namespace portable
} // namespace rexlib
