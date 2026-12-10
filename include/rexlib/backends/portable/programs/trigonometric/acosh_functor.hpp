// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse hyperbolic cosine of an element.
 *
 * Computes for one element what the `acosh` operation computes for each.
 */
struct acosh_functor
{
	/**
	 * @brief Take the inverse hyperbolic cosine of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The value whose hyperbolic cosine it is: the principal one, and
	 * a NaN for a real element less than one.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "acosh_functor.inl"
