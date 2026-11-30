// SPDX-License-Identifier: GPL-3.0-only

#include "sign.hpp"

#include <cmath>

namespace rexlib
{
namespace cpu
{

inline
bool sign_of(bool value) noexcept
{
	return value;
}

template <typename T>
inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
sign_of(T value) noexcept
{
	return static_cast<T>(value > T(0));
}

template <typename T>
inline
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
inline
typename std::enable_if<std::is_floating_point<T>::value, T>::type
sign_of(T value) noexcept
{
	if (std::isnan(value))
	{
		return value;
	}

	const auto positive = static_cast<T>(T(0) < value);
	const auto negative = static_cast<T>(value < T(0));
	return positive - negative;
}

template <typename T>
inline
std::complex<T> sign_of(const std::complex<T> &value) noexcept
{
	const auto magnitude = std::abs(value);
	if (magnitude == T(0))
	{
		return value;
	}

	return value / magnitude;
}

} // namespace cpu
} // namespace rexlib
