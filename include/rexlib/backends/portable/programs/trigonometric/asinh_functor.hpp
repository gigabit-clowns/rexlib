// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse hyperbolic sine of an element.
 *
 * Computes for one element what the `asinh` operation computes for each.
 */
struct asinh_functor
{
	/**
	 * @brief Take the inverse hyperbolic sine of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The value whose hyperbolic sine it is: the principal one.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "asinh_functor.inl"
