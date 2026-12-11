// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

/**
 * @brief Make the layout of a counter over every axis of a space.
 *
 * A counter is the layout of an operand whose offset at an element is the
 * position of the element in row-major order, the last axis varying
 * fastest. Added to a @ref joint_layout_builder beside the operands of a
 * traversal, it is reordered and coalesced with them, so its offset stays
 * that position whatever order the axes are walked in. Its strides are in
 * units of one position and its offset is zero.
 *
 * @param extents The extents of the space.
 * @return strided_layout The counter.
 */
REXLIB_API
strided_layout make_counter_layout(span<const std::size_t> extents);

/**
 * @brief Make the layout of a counter over some axes of a space.
 *
 * The counter counts the positions along the counted axes alone, in
 * row-major order: an axis that is not counted has a stride of zero and
 * adds nothing to the strides of the axes before it. Counting one axis
 * gives the coordinate along it; counting none gives zero everywhere.
 *
 * @param extents The extents of the space.
 * @param counted_axes The axes counted, ascending and without repetitions.
 * @return strided_layout The counter, of the rank of @p extents.
 * @throws std::out_of_range When a counted axis is not within the rank.
 * @throws std::invalid_argument When the counted axes are not ascending
 * or repeat an axis.
 */
REXLIB_API
strided_layout make_counter_layout(
	span<const std::size_t> extents,
	span<const std::size_t> counted_axes
);

} // namespace rexlib
