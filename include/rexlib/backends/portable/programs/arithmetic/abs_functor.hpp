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
 * @brief The absolute value of an element.
 *
 * Computes for one element what the `abs` operation computes for each.
 * The absolute value of a complex element is real.
 */
struct abs_functor
{
	/**
	 * @brief Get the absolute value of an unsigned element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element itself.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<std::is_unsigned<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Get the absolute value of a signed real element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element without its sign, wrapped to its type: the
	 * lowest signed integer is its own absolute value.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<
		!std::is_unsigned<T>::value && !is_complex_value<T>::value,
		T
	>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Get the absolute value of a complex element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T::value_type The magnitude of the element.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<
		is_complex_value<T>::value,
		typename T::value_type
	>::type
	operator()(const T &x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "abs_functor.inl"
