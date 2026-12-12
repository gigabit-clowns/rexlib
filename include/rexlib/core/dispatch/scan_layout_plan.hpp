// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class operand_descriptor;

/**
 * @brief The iteration of a scan along one axis.
 *
 * A scan visits its operands along the axis, a position at a time. The
 * elements of an operand at the same position along the axis form a slab.
 * An operand may have an extent of its own along the axis, so the operands
 * need not have as many slabs as each other.
 *
 * The plan splits the other axes in two. The axes more local than the scan
 * axis are the axes of a slab, judged by the strides of the operand that
 * is longest along the axis: the first of them if several are. The rest
 * are batch axes: the scan of a batch element does not depend on any
 * other. A scan whose slabs hold few elements goes line by line instead:
 * the axes of a slab are made batch axes too, and each slab is then one
 * element. A minimum no slab reaches, such as the largest std::size_t,
 * makes every scan go line by line.
 *
 * The operands are the outputs, in order, followed by the inputs, in
 * order.
 */
class scan_layout_plan
{
public:
	/**
	 * @brief Plan a scan along an axis.
	 *
	 * @param output_descriptors Descriptors of the outputs. The first gives
	 * the rank and the extents of the scan along every axis but @p axis.
	 * @param input_descriptors Descriptors of the inputs.
	 * @param axis The axis to scan along. Every operand has it, counted in
	 * the rank of the first output.
	 * @param minimum_slab_count The smallest number of elements a slab
	 * needs to hold for its axes not to be made batch axes.
	 *
	 * Every operand keeps its extent along @p axis and is broadcast to the
	 * extents of the first output along the others.
	 *
	 * @throws std::invalid_argument When there is no output, when an
	 * operand does not have the axis or when it cannot be broadcast.
	 * @throws std::out_of_range When the axis is not within the rank of the
	 * first output.
	 */
	REXLIB_API
	scan_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		std::size_t axis,
		std::size_t minimum_slab_count
	);

	scan_layout_plan(const scan_layout_plan &other) = delete;
	scan_layout_plan(scan_layout_plan &&other) noexcept = default;
	~scan_layout_plan() = default;

	scan_layout_plan& operator=(const scan_layout_plan &other) = delete;
	scan_layout_plan& operator=(scan_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the layout over the batch axes.
	 *
	 * @return const joint_layout& The batch layout, over every operand.
	 */
	REXLIB_API
	const joint_layout& get_batch_layout() const noexcept;

	/**
	 * @brief Get the layout of a slab.
	 *
	 * Every operand starts at zero: the layout displaces a pointer placed
	 * at the slab.
	 *
	 * @return const joint_layout& The slab layout, over every operand.
	 */
	REXLIB_API
	const joint_layout& get_slab_layout() const noexcept;

	/**
	 * @brief Get the number of elements of a slab.
	 *
	 * @return std::size_t The number of elements. It is one when a slab has
	 * no axes.
	 */
	REXLIB_API
	std::size_t get_slab_count() const noexcept;

	/**
	 * @brief Get the number of slabs of an operand: its extent along the
	 * scan axis.
	 *
	 * @param operand The index of the operand, below the number of
	 * operands.
	 * @return std::size_t The number of slabs.
	 */
	REXLIB_API
	std::size_t get_axis_extent(std::size_t operand) const noexcept;

	/**
	 * @brief Get the stride of an operand along the scan axis.
	 *
	 * @param operand The index of the operand, below the number of
	 * operands.
	 * @return std::ptrdiff_t The stride, in elements.
	 */
	REXLIB_API
	std::ptrdiff_t get_axis_stride(std::size_t operand) const noexcept;

private:
	joint_layout m_batch_layout;
	joint_layout m_slab_layout;
	std::size_t m_slab_count;
	std::vector<std::size_t> m_axis_extents;
	std::vector<std::ptrdiff_t> m_axis_strides;
};

} // namespace rexlib
