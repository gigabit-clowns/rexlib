// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element limited to an interval.
 *
 * Computes for one element what the `clip` operation computes for each.
 */
struct clip_functor
{
	/**
	 * @brief Limit an element to an interval.
	 *
	 * The lower bound is applied first, so the upper one is the result
	 * when the bounds cross.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param value The element.
	 * @param lower The lower bound.
	 * @param upper The upper bound.
	 * @return T The element, or the bound it is beyond. A NaN in any
	 * of the three is the result, as @ref maximum_of and
	 * @ref minimum_of order it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T value, T lower, T upper) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "clip_functor.inl"
