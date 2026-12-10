// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An angle in degrees, in radians.
 *
 * Computes for one element what the `radians` operation computes for each.
 */
struct radians_functor
{
	/**
	 * @brief Convert an angle from degrees to radians.
	 *
	 * The factor is the double nearest to pi / 180, written as a literal and
	 * converted to the type of the angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in degrees.
	 * @return T The angle, in radians.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "radians_functor.inl"
