// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The binary logarithm of an element.
 *
 * Computes for one element what the `log2` operation computes for each.
 */
struct log2_functor
{
	/**
	 * @brief Take the binary logarithm of a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return T Its logarithm in base two.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "log2_functor.inl"
