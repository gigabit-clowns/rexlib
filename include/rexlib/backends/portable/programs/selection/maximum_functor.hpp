// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The larger of two elements.
 *
 * Computes for one element what the `maximum` operation computes for each.
 */
struct maximum_functor
{
	/**
	 * @brief Take the larger of two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return T The larger, as @ref maximum_of orders them: a NaN
	 * wins from either side.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "maximum_functor.inl"
