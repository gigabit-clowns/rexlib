// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Whether the sign of an element is negative.
 *
 * Computes for one element what the `sign_bit` operation computes for each.
 */
struct sign_bit_functor
{
	/**
	 * @brief Read the sign of a floating point element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return bool Whether its sign bit is set, which it is in a
	 * negative zero and may be in a NaN.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sign_bit_functor.inl"
