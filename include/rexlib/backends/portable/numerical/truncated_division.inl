// SPDX-License-Identifier: GPL-3.0-only

#include "truncated_division.hpp"

#include "arithmetic.hpp"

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
truncated_div(T x, T y) noexcept
{
	return (y == T(0)) ? T(0) : static_cast<T>(x / y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
truncated_div(T x, T y) noexcept
{
	if (y == T(0))
	{
		return T(0);
	}
	if (y == T(-1))
	{
		// The quotient of the lowest integer does not fit its type.
		return difference_of(T(0), x);
	}

	return static_cast<T>(x / y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_unsigned<T>::value,
	T
>::type
truncated_mod(T x, T y) noexcept
{
	return (y == T(0)) ? T(0) : static_cast<T>(x % y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<
	std::is_integral<T>::value && std::is_signed<T>::value,
	T
>::type
truncated_mod(T x, T y) noexcept
{
	// By minus one every remainder is zero, but C leaves that of the lowest
	// integer undefined, as its quotient.
	return (y == T(0) || y == T(-1)) ? T(0) : static_cast<T>(x % y);
}

} // namespace portable
} // namespace rexlib
