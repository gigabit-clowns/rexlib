// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "softmax_statistics.hpp"

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The softmax of an element, from the statistics of its block.
 *
 * Computes for one element what the `softmax` operation computes for each,
 * once @ref softmax_statistics_reducer has reduced its block.
 */
struct softmax_map_functor
{
	/**
	 * @brief Divide the exponential of an element, relative to the largest
	 * one of its block, by the divisor of the block.
	 *
	 * @tparam T The type the element is computed in.
	 * @param value The element.
	 * @param statistics The statistics of its block.
	 * @return T The exponential of the difference, divided by the divisor.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T operator()(T value, softmax_statistics<T> statistics) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "softmax_map_functor.inl"
