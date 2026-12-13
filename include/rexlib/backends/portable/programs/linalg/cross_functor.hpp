// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <array>

namespace rexlib
{
namespace portable
{

/**
 * @brief The cross product of two vectors of three components.
 *
 * Computes for one pair of vectors what the `cross` operation computes for
 * each: component i of the result is
 *
 *     l[i + 1]·r[i + 2] − l[i + 2]·r[i + 1]
 *
 * with the indices taken modulo three, each product and the difference
 * rounded once in the type the components are computed in. An integer
 * product or difference wraps to the element type, as @ref product_of and
 * @ref difference_of compute them.
 *
 * Every component of both vectors is read before the result is returned,
 * so a caller may write the result over either vector.
 *
 * @see ops::cross_operation
 */
struct cross_functor
{
	/**
	 * @brief Take the cross product of two vectors.
	 *
	 * @tparam T The type the components are computed in.
	 * @param left The first vector, l.
	 * @param right The second vector, r.
	 * @return std::array<T, 3> The components of the product.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	std::array<T, 3> operator()(
		const std::array<T, 3> &left,
		const std::array<T, 3> &right
	) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "cross_functor.inl"
