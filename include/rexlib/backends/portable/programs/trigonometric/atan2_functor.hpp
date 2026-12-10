// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The angle of the point two elements are the coordinates of.
 *
 * Computes for one element what the `atan2` operation computes for each.
 */
struct atan2_functor
{
	/**
	 * @brief Take the angle of a point of the plane.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param y The ordinate of the point.
	 * @param x The abscissa of the point.
	 * @return T The angle from the positive abscissas to the point, in
	 * radians, in [-pi, pi]. The signs of both coordinates choose the
	 * quadrant, those of zeros included.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T y, T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "atan2_functor.inl"
