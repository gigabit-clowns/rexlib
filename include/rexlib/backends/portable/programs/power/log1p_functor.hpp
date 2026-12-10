// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The natural logarithm of one plus an element.
 *
 * Computes for one element what the `log1p` operation computes for each.
 */
struct log1p_functor
{
	/**
	 * @brief Take the natural logarithm of one plus a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The natural logarithm of one plus it, without the rounding of
	 * the sum near zero.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "log1p_functor.inl"
