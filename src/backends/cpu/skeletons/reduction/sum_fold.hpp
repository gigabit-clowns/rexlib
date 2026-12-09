// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief The fold that adds elements, for @ref fold_reduction_kernel.
 */
struct sum_fold
{
	/**
	 * @brief Add an element to an accumulator.
	 *
	 * @tparam T The accumulator type.
	 * @param accumulator The accumulator.
	 * @param value The element.
	 * @return T Their sum, as @ref portable::sum_of adds them.
	 */
	template <typename T>
	T operator()(const T &accumulator, const T &value) const noexcept;

	/**
	 * @brief Get the sum of no elements.
	 *
	 * @tparam T The accumulator type.
	 * @return T Zero.
	 */
	template <typename T>
	static T identity() noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "sum_fold.inl"
