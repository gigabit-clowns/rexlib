// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The sum of two elements.
 *
 * Computes for one element what the `add` operation computes for each.
 */
struct add_functor
{
	/**
	 * @brief Add two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first addend.
	 * @param y The second addend.
	 * @return T The sum, as @ref sum_of adds them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "add_functor.inl"
