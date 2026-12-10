// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The square root of an element.
 *
 * Computes for one element what the `sqrt` operation computes for each.
 */
struct sqrt_functor
{
	/**
	 * @brief Take the square root of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T Its square root: the principal value for a complex element,
	 * and a NaN for a negative real one.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sqrt_functor.inl"
