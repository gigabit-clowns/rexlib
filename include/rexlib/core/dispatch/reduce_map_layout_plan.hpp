// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

/**
 * @brief The traversal of a reduction along a set of axes followed by a map
 * of every element.
 *
 * The axes split the iteration space into blocks: the elements that differ
 * only in their position along the axes. The reduction computes one
 * statistics element per block and the map hands every element the
 * statistics of its block.
 *
 * The statistics are an array with the extents of the other axes, contiguous
 * and in row major order, of an element type the backend chooses. A block
 * that has no other axis has one element.
 *
 * The plan holds the layouts of the reduction, as a
 * @ref reduction_layout_plan whose output is the statistics, and the layout
 * of the map.
 */
class reduce_map_layout_plan
{
public:
	/**
	 * @brief Plan the iteration over a set of axes.
	 *
	 * The extents of the first output are the iteration space. The inputs
	 * are broadcast to it.
	 *
	 * @param output_descriptors Descriptors of the outputs. At least one is
	 * needed.
	 * @param input_descriptors Descriptors of the inputs. At least one is
	 * needed.
	 * @param axes The axes being reduced, in any order and without
	 * repetitions.
	 *
	 * @throws std::invalid_argument When there is no output or no input,
	 * or when an input cannot be broadcast to the first output.
	 * @throws std::out_of_range When an axis is not within the rank of the
	 * first output.
	 */
	REXLIB_API
	reduce_map_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const std::size_t> axes
	);

	reduce_map_layout_plan(const reduce_map_layout_plan &other) = delete;
	reduce_map_layout_plan(reduce_map_layout_plan &&other) noexcept = default;
	~reduce_map_layout_plan() = default;

	reduce_map_layout_plan&
	operator=(const reduce_map_layout_plan &other) = delete;
	reduce_map_layout_plan&
	operator=(reduce_map_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the layouts of the reduction.
	 *
	 * Its kept layout holds the inputs, in order, and then the statistics.
	 * Its reduced layout holds the inputs, in order, each starting at zero:
	 * it displaces the pointer the kept layout has placed. It folds as many
	 * elements into each block as the product of the reduced extents: one
	 * when no axis is reduced and zero when one of them is empty.
	 *
	 * @return const reduction_layout_plan& The layouts.
	 */
	REXLIB_API
	const reduction_layout_plan& get_reduction_layouts() const noexcept;

	/**
	 * @brief Get the layout of the map, over every axis.
	 *
	 * Its operands are the outputs, in order, the inputs, in order, and the
	 * statistics. The statistics do not advance along the reduced axes.
	 *
	 * @return const joint_layout& The map layout.
	 */
	REXLIB_API
	const joint_layout& get_map_layout() const noexcept;

	/**
	 * @brief Get the number of blocks.
	 *
	 * The product of the extents that are not reduced, which is the number
	 * of elements of the statistics.
	 *
	 * @return std::size_t The number of blocks.
	 */
	REXLIB_API
	std::size_t get_block_count() const noexcept;

private:
	reduction_layout_plan m_reduction_layouts;
	joint_layout m_map_layout;
	std::size_t m_block_count;
};

} // namespace rexlib
