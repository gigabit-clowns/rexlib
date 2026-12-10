// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The exponential of an element.
 *
 * Computes for one element what the `exp` operation computes for each.
 */
struct exp_functor
{
	/**
	 * @brief Raise the base of the natural logarithms to an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T The base of the natural logarithms raised to it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "exp_functor.inl"
