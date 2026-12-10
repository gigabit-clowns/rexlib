// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The hyperbolic tangent of an element.
 *
 * Computes for one element what the `tanh` operation computes for each.
 */
struct tanh_functor
{
	/**
	 * @brief Take the hyperbolic tangent of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T Its hyperbolic tangent.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "tanh_functor.inl"
