// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief One of two elements, as a condition chooses.
 *
 * Computes for one element what the `where` operation computes for each.
 */
struct where_functor
{
	/**
	 * @brief Choose between two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param condition The condition.
	 * @param on_true The element of a true condition.
	 * @param on_false The element of a false condition.
	 * @return T The element chosen, unchanged.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(bool condition, T on_true, T on_false) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "where_functor.inl"
