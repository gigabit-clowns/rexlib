// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse hyperbolic tangent of an element.
 *
 * Computes for one element what the `atanh` operation computes for each.
 */
struct atanh_functor
{
	/**
	 * @brief Take the inverse hyperbolic tangent of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The value whose hyperbolic tangent it is: the principal one, and
	 * a NaN for a real element outside [-1, 1].
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "atanh_functor.inl"
