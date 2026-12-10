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
 * @brief Whether an element is infinite.
 *
 * Computes for one element what the `is_inf` operation computes for each.
 */
struct is_inf_functor
{
	/**
	 * @brief Test a real element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return bool Whether it is infinite.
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
	 * @return bool Whether either of its parts is infinite.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, bool>::type
	operator()(const T &x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "is_inf_functor.inl"
