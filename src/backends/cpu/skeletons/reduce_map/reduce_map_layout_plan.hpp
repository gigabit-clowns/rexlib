// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief The iteration of a reduction along a set of axes followed by a map
 * of every element.
 *
 * The axes split the iteration space into blocks: the elements that differ
 * only in their position along the axes. The reduction computes one
 * statistics element per block and the map hands every element the
 * statistics of its block.
 *
 * The statistics are an array with the extents of the other axes, contiguous
 * and in row major order. A block that has no other axis has one element.
 *
 * The plan holds the two layouts of the reduction, as
 * @ref reduction_layout_plan does, and the layout of the map.
 *
 * @see run_reduction_vector_loop
 * @see run_elementwise_vector_loop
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
	 * @pre There is an output and an input, and every axis is within the
	 * rank of the first output: the operation's rule guarantees both.
	 * @throws std::invalid_argument When an operand cannot be broadcast to
	 * the first output.
	 */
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
	 * @brief Get the layout over the axes that are not reduced.
	 *
	 * Its operands are the inputs, in order, followed by the statistics.
	 *
	 * @return const joint_layout& The kept layout.
	 */
	const joint_layout& get_kept_layout() const noexcept;

	/**
	 * @brief Get the layout over the reduced axes.
	 *
	 * Its operands are the inputs, in order. Each starts at zero: it
	 * displaces the pointer the kept layout has placed.
	 *
	 * @return const joint_layout& The reduced layout.
	 */
	const joint_layout& get_reduced_layout() const noexcept;

	/**
	 * @brief Get the layout of the map, over every axis.
	 *
	 * Its operands are the outputs, in order, the inputs, in order, and the
	 * statistics. The statistics do not advance along the reduced axes.
	 *
	 * @return const joint_layout& The map layout.
	 */
	const joint_layout& get_map_layout() const noexcept;

	/**
	 * @brief Get the number of elements of a block.
	 *
	 * The product of the reduced extents: one when no axis is reduced and
	 * zero when one of them is empty.
	 *
	 * @return std::size_t The number of elements.
	 */
	std::size_t get_reduction_count() const noexcept;

	/**
	 * @brief Get the number of blocks.
	 *
	 * The product of the extents that are not reduced, which is the number
	 * of elements of the statistics.
	 *
	 * @return std::size_t The number of blocks.
	 */
	std::size_t get_block_count() const noexcept;

private:
	joint_layout m_kept_layout;
	joint_layout m_reduced_layout;
	joint_layout m_map_layout;
	std::size_t m_reduction_count;
	std::size_t m_block_count;
};

} // namespace cpu
} // namespace rexlib
