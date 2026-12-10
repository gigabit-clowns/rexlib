// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The hyperbolic sine of an element.
 *
 * Computes for one element what the `sinh` operation computes for each.
 */
struct sinh_functor
{
	/**
	 * @brief Take the hyperbolic sine of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T Its hyperbolic sine.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sinh_functor.inl"
