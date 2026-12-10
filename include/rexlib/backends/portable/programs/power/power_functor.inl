// SPDX-License-Identifier: GPL-3.0-only

#include "power_functor.hpp"

#include "../../numerical/integer_power.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_integral<T>::value, T>::type
power_functor::operator()(T base, T exponent) const noexcept
{
	return integer_power(base, exponent);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
power_functor::operator()(T base, T exponent) const noexcept
{
	using std::pow;
	return pow(base, exponent);
}

} // namespace portable
} // namespace rexlib
