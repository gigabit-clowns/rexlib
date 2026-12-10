// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The inverse cosine of an element.
 *
 * Computes for one element what the `acos` operation computes for each.
 */
struct acos_functor
{
	/**
	 * @brief Take the inverse cosine of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The angle whose cosine it is, in radians: the principal value,
	 * and a NaN for a real element outside [-1, 1].
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "acos_functor.inl"
