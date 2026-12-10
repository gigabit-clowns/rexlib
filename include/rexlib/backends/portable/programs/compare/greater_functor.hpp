// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Whether an element is greater than another.
 *
 * Computes for one element what the `greater` operation computes for each.
 */
struct greater_functor
{
	/**
	 * @brief Compare two booleans, of which true is the greater.
	 *
	 * @param x The first boolean.
	 * @param y The second boolean.
	 * @return bool Whether the first is true and the second is false.
	 */
	REXLIB_PORTABLE_FUNCTION
	bool operator()(bool x, bool y) const noexcept;

	/**
	 * @brief Compare two real elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether the first is greater than the second.
	 * False when either is a NaN.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "greater_functor.inl"
