// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The greatest integer not greater than an element.
 *
 * Computes for one element what the `floor` operation computes for each.
 */
struct floor_functor
{
	/**
	 * @brief Round a floating point element downwards.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T The greatest integer not greater than it. An infinity or a NaN
	 * is returned as it is.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "floor_functor.inl"
