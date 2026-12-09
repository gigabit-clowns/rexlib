// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The product of two elements.
 *
 * Computes for one element what the `multiply` operation computes for each.
 */
struct multiply_functor
{
	/**
	 * @brief Multiply two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first factor.
	 * @param y The second factor.
	 * @return T The product, as @ref product_of multiplies them.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "multiply_functor.inl"
