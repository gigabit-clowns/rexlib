// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "element_index_tags.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class joint_layout_builder;

namespace cuda
{

/**
 * @brief Add the index operands of a kernel that is handed no index, which
 * is none.
 *
 * @param builder The builder.
 * @param extents The extents of the outputs.
 * @param core_rank The number of core axes of the outputs.
 */
void add_index_operands(
	joint_layout_builder &builder,
	span<const std::size_t> extents,
	std::size_t core_rank,
	no_index_tag
) noexcept;

/**
 * @brief Add the operand whose offset is the index of the element being
 * visited within the core of the outputs.
 *
 * The operand has row-major strides over the last @p core_rank axes, none
 * over the others, and no offset. Its elements are one unit apart, so that a
 * kernel finds the index where it finds the offset in bytes of any other
 * operand. The builder reorders and coalesces it together with every other
 * operand, so its offset stays the index whatever order the axes are walked
 * in.
 *
 * @param builder The builder. Its iteration space must have @p extents, and
 * it must already hold every other operand.
 * @param extents The extents of the outputs, in axis order.
 * @param core_rank The number of core axes of the outputs, at most the
 * number of @p extents.
 * @throws std::out_of_range If there are fewer extents than core axes.
 */
void add_index_operands(
	joint_layout_builder &builder,
	span<const std::size_t> extents,
	std::size_t core_rank,
	core_index_tag
);

} // namespace cuda
} // namespace rexlib
