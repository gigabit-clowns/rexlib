// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The hypotenuse of the triangle two elements are the legs of.
 *
 * Computes for one element what the `hypot` operation computes for each.
 */
struct hypot_functor
{
	/**
	 * @brief Take the length of a hypotenuse.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x One leg.
	 * @param y The other leg.
	 * @return T The square root of the sum of their squares, without
	 * the overflow or the underflow of the squares.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "hypot_functor.inl"
