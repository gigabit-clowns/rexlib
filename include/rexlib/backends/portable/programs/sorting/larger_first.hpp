// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The order of a selection that puts the larger of two elements
 * first.
 *
 * The order the `top_k` operation selects by. A NaN goes before every
 * number, as @ref exceeds has it, and two elements neither of which goes
 * before the other tie: NaNs among themselves and zeros of opposite signs
 * included. @ref ranks_before breaks such ties by position.
 */
struct larger_first
{
	/**
	 * @brief Tell whether an element goes before another.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether @p x goes before @p y, as @ref exceeds tells. It
	 * does not for two equal elements.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "larger_first.inl"
