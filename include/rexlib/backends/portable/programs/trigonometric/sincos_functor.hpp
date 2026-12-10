// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <utility>

namespace rexlib
{
namespace portable
{

/**
 * @brief The sine and the cosine of an element.
 *
 * Computes for one element what the `sincos` operation computes for each.
 * It returns both outputs of the operation, in its order.
 */
struct sincos_functor
{
	/**
	 * @brief Take the sine and the cosine of an angle.
	 *
	 * @tparam T The type the element is computed in.
	 * @param x The angle, in radians.
	 * @return std::pair<T, T> Its sine and its cosine.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	std::pair<T, T> operator()(T x) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "sincos_functor.inl"
