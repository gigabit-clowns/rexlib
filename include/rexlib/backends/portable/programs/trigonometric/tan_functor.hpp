// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The tangent of an element.
 *
 * Computes for one element what the `tan` operation computes for each.
 */
struct tan_functor
{
	/**
	 * @brief Take the tangent of an angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in radians.
	 * @return T Its tangent.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "tan_functor.inl"
