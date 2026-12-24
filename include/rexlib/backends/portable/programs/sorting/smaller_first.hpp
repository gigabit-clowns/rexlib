// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The order that puts the smaller of two elements first.
 *
 * The order the `sort` and `argsort` operations arrange a line in, the
 * reverse of @ref larger_first. A NaN goes after every number, and two
 * elements neither of which goes before the other tie: NaNs among
 * themselves and zeros of opposite signs included. @ref ranks_before breaks
 * such ties by position.
 */
struct smaller_first
{
	/**
	 * @brief Tell whether an element goes before another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether @p x goes before @p y, which is whether @p y
	 * exceeds @p x, as @ref exceeds tells. It does not for two equal
	 * elements.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "smaller_first.inl"
