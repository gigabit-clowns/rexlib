// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The cosine of an element.
 *
 * Computes for one element what the `cos` operation computes for each.
 */
struct cos_functor
{
	/**
	 * @brief Take the cosine of an angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in radians.
	 * @return T Its cosine.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "cos_functor.inl"
