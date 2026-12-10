// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The bitwise disjunction of two elements.
 *
 * Computes for one element what the `bitwise_or` operation computes for each.
 */
struct bitwise_or_functor
{
	/**
	 * @brief Combine two booleans.
	 *
	 * @param x The first boolean.
	 * @param y The second boolean.
	 * @return bool Whether either is true.
	 */
	REXLIB_PORTABLE_FUNCTION
	bool operator()(bool x, bool y) const noexcept;

	/**
	 * @brief Combine the bits of two integers.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first integer.
	 * @param y The second integer.
	 * @return T The bits that are set in either.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "bitwise_or_functor.inl"
