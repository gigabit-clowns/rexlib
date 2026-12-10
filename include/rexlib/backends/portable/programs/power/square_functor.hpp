// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element multiplied by itself.
 *
 * Computes for one element what the `square` operation computes for each.
 */
struct square_functor
{
	/**
	 * @brief Multiply an element by itself.
	 *
	 * Multiplying rather than raising to two keeps an integer exact and
	 * costs one product.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Its square, as @ref product_of multiplies: wrapped to
	 * its type for an integer.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "square_functor.inl"
