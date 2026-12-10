// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The integer nearest to an element, halves going to the even one.
 *
 * Computes for one element what the `round` operation computes for each.
 */
struct round_functor
{
	/**
	 * @brief Round a floating point element to the nearest integer.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The nearest integer, as @ref round_half_to_even
	 * computes it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "round_functor.inl"
