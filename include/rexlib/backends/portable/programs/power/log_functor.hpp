// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The natural logarithm of an element.
 *
 * Computes for one element what the `log` operation computes for each.
 */
struct log_functor
{
	/**
	 * @brief Take the natural logarithm of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element, a floating point or a complex value.
	 * @return T Its natural logarithm: the principal value for a complex
	 * element, and a NaN for a negative real one.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "log_functor.inl"
