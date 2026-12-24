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
 * @brief The quotient of two elements.
 *
 * Computes for one element what the `divide` operation computes for each.
 */
struct divide_functor
{
	/**
	 * @brief Divide an integer by another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The quotient, as @ref truncated_div computes it: rounded
	 * towards zero, and zero when the divisor is zero.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<std::is_integral<T>::value, T>::type
	operator()(T x, T y) const noexcept;

	/**
	 * @brief Divide a floating point or a complex element by another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The quotient.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!std::is_integral<T>::value, T>::type
	operator()(T x, T y) const noexcept;

	/**
	 * @brief Divide a complex element by a real one.
	 *
	 * @tparam T The complex type.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The quotient: each part of @p x divided by @p y.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, T>::type
	operator()(const T &x, const typename T::value_type &y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "divide_functor.inl"
