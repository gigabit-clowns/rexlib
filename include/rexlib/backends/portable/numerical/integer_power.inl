// SPDX-License-Identifier: GPL-3.0-only

#include "integer_power.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

namespace detail
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_unsigned<T>::value, bool>::type
is_negative(T) noexcept
{
	return false;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_unsigned<T>::value, bool>::type
is_negative(T value) noexcept
{
	return value < T(0);
}

} // namespace detail

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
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

	// The products are taken in an unsigned type, which wraps, and in one
	// no narrower than unsigned int, so that they are not promoted to int.
	using unsigned_type = typename std::make_unsigned<T>::type;
	using product_type =
		typename std::common_type<unsigned_type, unsigned>::type;

	auto factor = static_cast<product_type>(static_cast<unsigned_type>(base));
	product_type result(1);
	while (exponent > T(0))
	{
		if (exponent % T(2) != T(0))
		{
			result *= factor;
		}

		factor *= factor;
		exponent = static_cast<T>(exponent / T(2));
	}

	return static_cast<T>(result);
}

} // namespace portable
} // namespace rexlib
