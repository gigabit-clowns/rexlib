// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief An element with its bits inverted.
 *
 * Computes for one element what the `bitwise_not` operation computes for each.
 */
struct bitwise_not_functor
{
	/**
	 * @brief Negate a boolean.
	 *
	 * @param x The boolean.
	 * @return bool Whether it is false.
	 */
	REXLIB_PORTABLE_FUNCTION
	bool operator()(bool x) const noexcept;

	/**
	 * @brief Invert the bits of an integer.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The integer.
	 * @return T The integer with every bit inverted.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "bitwise_not_functor.inl"
