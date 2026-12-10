// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element without its fractional part.
 *
 * Computes for one element what the `trunc` operation computes for each.
 */
struct trunc_functor
{
	/**
	 * @brief Round a floating point element towards zero.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The integer nearest to it that is not farther from zero. An
	 * infinity or a NaN is returned as it is.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "trunc_functor.inl"
