// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief An element raised to another.
 *
 * Computes for one element what the `power` operation computes for each.
 */
struct power_functor
{
	/**
	 * @brief Raise an integer to an integer.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param base The base.
	 * @param exponent The exponent.
	 * @return T The power, as @ref integer_power computes it: wrapped
	 * to its type, and truncated towards zero for a negative exponent.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<std::is_integral<T>::value, T>::type
	operator()(T base, T exponent) const noexcept;

	/**
	 * @brief Raise a floating point or a complex element to another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param base The base.
	 * @param exponent The exponent.
	 * @return T The power: the principal value for complex elements.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!std::is_integral<T>::value, T>::type
	operator()(T base, T exponent) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "power_functor.inl"
