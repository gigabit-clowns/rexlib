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
 * @brief The multiplicative inverse of an element.
 *
 * Computes for one element what the `reciprocal` operation computes for each.
 */
struct reciprocal_functor
{
	/**
	 * @brief Invert a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T One divided by it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Invert a complex element.
	 *
	 * The one it divides is a complex value, built from its two parts,
	 * so that the division is that of two complex values.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T One divided by it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, T>::type
	operator()(const T &x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "reciprocal_functor.inl"
