// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Two raised to an element.
 *
 * Computes for one element what the `exp2` operation computes for each.
 */
struct exp2_functor
{
	/**
	 * @brief Raise two to a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Two raised to it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "exp2_functor.inl"
