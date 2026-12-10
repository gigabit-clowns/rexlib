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
 * @brief The angle of an element in the complex plane.
 *
 * Computes for one element what the `angle` operation computes for each.
 */
struct angle_functor
{
	/**
	 * @brief Take the angle of a floating point element.
	 *
	 * It is the angle of the point of the real axis, which
	 * `atan2(0, x)` gives as well: none to the right of the origin and
	 * half a turn to the left of it, where a negative zero is.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Zero, pi or, for a NaN, the NaN.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	typename std::enable_if<!is_complex_value<T>::value, T>::type
	operator()(T x) const noexcept;

	/**
	 * @brief Take the angle of a complex element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T::value_type Its argument, in radians, in [-pi, pi].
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

#include "angle_functor.inl"
