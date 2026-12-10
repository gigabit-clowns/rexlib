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
 * @brief The complex conjugate of an element.
 *
 * Computes for one element what the `conjugate` operation computes for each.
 */
struct conjugate_functor
{
	/**
	 * @brief Conjugate a real element, which is its own conjugate.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Conjugate a complex element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The element with the sign of its imaginary part changed.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<is_complex_value<T>::value, T>::type
	operator()(const T &x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "conjugate_functor.inl"
