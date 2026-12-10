// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The remainder of the division of two elements.
 *
 * Computes for one element what the `modulo` operation computes for each.
 */
struct modulo_functor
{
	/**
	 * @brief Get the remainder of dividing an element by another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The remainder, as @ref floor_mod computes it: it has the sign
	 * of the divisor.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "modulo_functor.inl"
