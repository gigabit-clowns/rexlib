// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The difference of two elements.
 *
 * Computes for one element what the `subtract` operation computes for each.
 */
struct subtract_functor
{
	/**
	 * @brief Subtract an element from another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The minuend.
	 * @param y The subtrahend.
	 * @return T The difference, as @ref difference_of subtracts them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "subtract_functor.inl"
