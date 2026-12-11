// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class joint_layout_builder;
class strided_layout;

/**
 * @brief Add an operand to a layout over some of its axes, placed at its
 * offset.
 *
 * The operand is added with its extents and strides along the axes, in the
 * order of the axes, and with its own offset. A traversal split into
 * several layouts, such as the kept and the reduced axes of a reduction,
 * places an operand with this in the layout walked first.
 *
 * @param builder The builder of the layout.
 * @param layout The layout of the operand.
 * @param axes The axes of the operand the layout runs over.
 * @throws std::out_of_range When an axis is not within the rank of the
 * operand.
 */
REXLIB_API
void add_operand_along(
	joint_layout_builder &builder,
	const strided_layout &layout,
	span<const std::size_t> axes
);

/**
 * @brief Add an operand to a layout over some of its axes, with an offset
 * of zero.
 *
 * The layout then displaces a pointer that another layout has placed.
 *
 * @param builder The builder of the layout.
 * @param layout The layout of the operand.
 * @param axes The axes of the operand the layout runs over.
 * @throws std::out_of_range When an axis is not within the rank of the
 * operand.
 */
REXLIB_API
void add_displacement_along(
	joint_layout_builder &builder,
	const strided_layout &layout,
	span<const std::size_t> axes
);

} // namespace rexlib
