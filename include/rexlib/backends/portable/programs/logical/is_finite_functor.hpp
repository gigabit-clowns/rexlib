// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"
#include "../../numerical/is_complex_value.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

/**
 * @brief Whether an element is neither infinite nor not a number.
 *
 * Computes for one element what the `is_finite` operation computes for each.
 */
struct is_finite_functor
{
	/**
	 * @brief Test a real element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return bool Whether it is neither infinite nor a NaN.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<T>::value, bool>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Test a complex element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return bool Whether neither of its parts is infinite or a NaN.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, bool>::type
	operator()(const T &x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "is_finite_functor.inl"
