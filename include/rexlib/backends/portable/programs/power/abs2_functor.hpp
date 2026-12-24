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
 * @brief The squared modulus of an element.
 *
 * Computes for one element what the `abs2` operation computes for each.
 * The squared modulus of a complex element is real.
 */
struct abs2_functor
{
	/**
	 * @brief Get the squared modulus of a real element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Its square, as @ref product_of multiplies: wrapped to
	 * its type for an integer.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Get the squared modulus of a complex element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T::value_type The sum of the squares of its parts: NaN where
	 * either part is, whatever the other.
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

#include "abs2_functor.inl"
