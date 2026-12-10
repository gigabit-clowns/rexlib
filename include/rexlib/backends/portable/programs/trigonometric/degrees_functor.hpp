// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An angle in radians, in degrees.
 *
 * Computes for one element what the `degrees` operation computes for each.
 */
struct degrees_functor
{
	/**
	 * @brief Convert an angle from radians to degrees.
	 *
	 * The factor is the double nearest to 180 / pi, written as a literal and
	 * converted to the type of the angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in radians.
	 * @return T The angle, in degrees.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "degrees_functor.inl"
