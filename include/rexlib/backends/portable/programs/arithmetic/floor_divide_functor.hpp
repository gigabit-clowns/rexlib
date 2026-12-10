// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The quotient of two elements, rounded down.
 *
 * Computes for one element what the `floor_divide` operation computes for each.
 */
struct floor_divide_functor
{
	/**
	 * @brief Divide an element by another and round the quotient down.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The quotient, as @ref floor_div rounds it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "floor_divide_functor.inl"
