// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief Whether two elements are different.
 *
 * Computes for one element what the `not_equal` operation computes for each.
 */
struct not_equal_functor
{
	/**
	 * @brief Compare two elements.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The first element.
	 * @param y The second element.
	 * @return bool Whether they are different. A NaN is different
	 * from every element, itself included.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	bool operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "not_equal_functor.inl"
