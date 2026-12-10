// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The exponential of an element, minus one.
 *
 * Computes for one element what the `expm1` operation computes for each.
 */
struct expm1_functor
{
	/**
	 * @brief Raise the base of the natural logarithms to a floating point
	 * element and subtract one.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The base of the natural logarithms raised to it, minus one,
	 * without the cancellation of the subtraction near zero.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "expm1_functor.inl"
