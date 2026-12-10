// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The negation of an element.
 *
 * Computes for one element what the `logical_not` operation computes for each.
 */
struct logical_not_functor
{
	/**
	 * @brief Negate the truth value of an element.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The element.
	 * @return bool Whether it is false, as @ref boolean_cast reads it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "logical_not_functor.inl"
