// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <utility>

namespace rexlib
{
namespace portable
{

/**
 * @brief The quotient of two elements, rounded down, and its remainder.
 *
 * Computes for one element what the `divmod` operation computes for each.
 * It returns both outputs of the operation, in its order.
 */
struct divmod_functor
{
	/**
	 * @brief Divide an element by another, with the remainder.
	 *
	 * @tparam T The type the elements are computed in.
	 * @param x The dividend.
	 * @param y The divisor.
	 * @return std::pair<T, T> The quotient, as @ref floor_div rounds it,
	 * and the remainder, as @ref floor_mod computes it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	std::pair<T, T> operator()(T x, T y) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "divmod_functor.inl"
