// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse sine of an element.
 *
 * Computes for one element what the `asin` operation computes for each.
 */
struct asin_functor
{
	/**
	 * @brief Take the inverse sine of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The angle whose sine it is, in radians: the principal value, and
	 * a NaN for a real element outside [-1, 1].
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "asin_functor.inl"
