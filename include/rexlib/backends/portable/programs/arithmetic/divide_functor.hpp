// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The quotient of two elements.
 *
 * Computes for one element what the `divide` operation computes for each.
 */
struct divide_functor
{
	/**
	 * @brief Divide an element by another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return T The quotient as C++ divides them, so that of two integers is
	 * rounded towards zero.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "divide_functor.inl"
