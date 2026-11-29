// SPDX-License-Identifier: GPL-3.0-only

#include "integer_power.hpp"

#include <type_traits>

namespace rexlib
{
namespace cpu
{

namespace detail
{

template <typename T>
inline
typename std::enable_if<std::is_unsigned<T>::value, bool>::type
is_negative(T) noexcept
{
	return false;
}

template <typename T>
inline
typename std::enable_if<!std::is_unsigned<T>::value, bool>::type
is_negative(T value) noexcept
{
	return value < T(0);
}

} // namespace detail

template <typename T>
inline
T integer_power(T base, T exponent) noexcept
{
	if (detail::is_negative(exponent))
	{
		if (base == T(1))
		{
			return T(1);
		}
		if (base == static_cast<T>(-1))
		{
			// Alternates with the parity of the exponent.
			return (exponent % T(2) == T(0)) ? T(1) : static_cast<T>(-1);
		}

		return T(0);
	}

	T result(1);
	while (exponent > T(0))
	{
		if (exponent % T(2) != T(0))
		{
			result = static_cast<T>(result * base);
		}

		base = static_cast<T>(base * base);
		exponent = static_cast<T>(exponent / T(2));
	}

	return result;
}

} // namespace cpu
} // namespace rexlib
