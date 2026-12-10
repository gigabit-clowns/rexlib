// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The sine of an element.
 *
 * Computes for one element what the `sin` operation computes for each.
 */
struct sin_functor
{
	/**
	 * @brief Take the sine of an angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in radians.
	 * @return T Its sine.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sin_functor.inl"
