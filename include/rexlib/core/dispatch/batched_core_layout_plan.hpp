// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class operand_descriptor;

/**
 * @brief The index a batched_core_layout_plan adds to its layouts for the
 * walk of the core.
 */
enum class batched_core_indexing
{
	/// No index.
	none,
	/// The counter, split between the batch layout and the core layout.
	linear,
	/// The position along each core axis, in the core layout alone.
	per_core_axis
};

/**
 * @brief The iteration of an operation over its batch elements, and the
 * core of every operand at each of them.
 *
 * The frame is that of the outputs: its core axes are the core of the
 * outputs, and the batch axes are the rest. The batch layout visits every
 * batch element once. The operand offsets belong to the batch layout alone:
 * a core starts at the pointer the batch layout places.
 *
 * An input either carries the core of the outputs or has a core of its own,
 * possibly without axes. A core of its own lies where the shape rule places
 * the cores: on its trailing axes, or on the core axes of the frame when
 * the operation names them. The core of an operand is kept as its extents
 * and strides. The core layout walks the core of the outputs
 * through the outputs and the inputs carrying it.
 *
 * The walk of the core may be handed an index. A linear one is the counter:
 * the row-major position of an element among the elements of the result
 * that share the values of every input with a core of its own. It is split
 * in two operands, one in the batch layout and one in the core layout, whose
 * offsets add up to it. An index per core axis is the position of an
 * element along that axis, an operand of the core layout alone, as
 * @ref make_counter_layout counts it.
 */
class batched_core_layout_plan
{
public:
	/**
	 * @brief Plan the batch loop of an operation.
	 *
	 * @param frame The axes of the outputs, split into their core and their
	 * batch axes.
	 * @param output_descriptors Descriptors of the outputs, each of the
	 * extents of the frame.
	 * @param input_descriptors Descriptors of the inputs.
	 * @param input_cores The core of every input, as the shape rule declares
	 * it.
	 * @param placement Where the shape rule places the cores.
	 * @param core_inputs The inputs carrying the core of the outputs,
	 * ascending. An empty core marks one broadcast against the batch axes.
	 * Every other input has a core of its own: as many trailing axes of it
	 * as its core declares, or its axes on the core axes of the frame when
	 * the cores are placed on named axes.
	 * @param indexing Selects the index within the core.
	 * @throws std::invalid_argument When there is no output, when the cores
	 * do not match the inputs, when an input with a core of its own leads it
	 * with a run of axes, does not have its axes or has more than three, or
	 * when an operand does not broadcast to the frame.
	 */
	REXLIB_API
	batched_core_layout_plan(
		core_frame frame,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const core_dimensions_descriptor> input_cores,
		core_placement placement,
		span<const std::size_t> core_inputs,
		batched_core_indexing indexing
	);
	batched_core_layout_plan(const batched_core_layout_plan &other) = delete;
	batched_core_layout_plan(batched_core_layout_plan &&other) noexcept =
		default;
	~batched_core_layout_plan() = default;

	batched_core_layout_plan&
	operator=(const batched_core_layout_plan &other) = delete;
	batched_core_layout_plan&
	operator=(batched_core_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the core axes and the batch axes of the result.
	 *
	 * @return const core_frame& The frame.
	 */
	REXLIB_API
	const core_frame& get_frame() const noexcept;

	/**
	 * @brief Get the layout over the batch axes.
	 *
	 * Its operands are the outputs, in order, followed by the inputs, in
	 * order, followed by the batch part of the counter when there is one.
	 *
	 * @return const joint_layout& The batch layout.
	 */
	REXLIB_API
	const joint_layout& get_batch_layout() const noexcept;

	/**
	 * @brief Get the layout that walks the core of the outputs.
	 *
	 * Its operands are the outputs, in order, followed by the inputs
	 * carrying the core of the outputs, in order, followed by the core part
	 * of the counter, or the index of each core axis, in order, when the
	 * plan was asked for it.
	 *
	 * @return const joint_layout& The core layout.
	 */
	REXLIB_API
	const joint_layout& get_core_layout() const noexcept;

	/**
	 * @brief Get the number of batch elements.
	 *
	 * @return std::size_t The product of the batch extents.
	 */
	REXLIB_API
	std::size_t get_batch_count() const noexcept;

	/**
	 * @brief Get the number of elements in the core of the outputs.
	 *
	 * @return std::size_t The product of the core extents.
	 */
	REXLIB_API
	std::size_t get_core_count() const noexcept;

	/**
	 * @brief Get the strides of an output along the core axes.
	 *
	 * @param output The index of the output.
	 * @return span<const std::ptrdiff_t> One stride per core axis of the
	 * frame, ascending.
	 */
	REXLIB_API
	span<const std::ptrdiff_t> get_output_core_strides(
		std::size_t output
	) const noexcept;

	/**
	 * @brief Get the extents of the core of an input.
	 *
	 * @param input The index of the input.
	 * @return span<const std::size_t> The extents of the core axes of the
	 * frame for an input carrying the core of the outputs, and of its own
	 * core otherwise.
	 */
	REXLIB_API
	span<const std::size_t> get_input_core_extents(
		std::size_t input
	) const noexcept;

	/**
	 * @brief Get the strides of an input along its core.
	 *
	 * @param input The index of the input.
	 * @return span<const std::ptrdiff_t> One stride per axis of its core.
	 */
	REXLIB_API
	span<const std::ptrdiff_t> get_input_core_strides(
		std::size_t input
	) const noexcept;

private:
	core_frame m_frame;
	joint_layout m_batch_layout;
	joint_layout m_core_layout;
	std::vector<std::vector<std::ptrdiff_t>> m_output_core_strides;
	std::vector<std::vector<std::size_t>> m_input_core_extents;
	std::vector<std::vector<std::ptrdiff_t>> m_input_core_strides;
	std::size_t m_batch_count;
	std::size_t m_core_count;
};

} // namespace rexlib
