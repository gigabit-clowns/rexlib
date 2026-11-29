// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief The lift that enters an element as its truth value, for
 * @ref fold_reduction_kernel.
 */
struct boolean_lift
{
	/**
	 * @brief Read an element as a truth value.
	 *
	 * @tparam Accumulator The accumulator type.
	 * @tparam T The element type.
	 * @param value The element.
	 * @return Accumulator Whether the element is true, as
	 * @ref boolean_cast reads it.
	 */
	template <typename Accumulator, typename T>
	static Accumulator apply(const T &value) noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "boolean_lift.inl"
