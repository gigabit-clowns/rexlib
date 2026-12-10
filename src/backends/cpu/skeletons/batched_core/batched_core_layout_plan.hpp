// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <type_traits>
#include <vector>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief The index a batch loop over a batched_core_layout_plan is handed
 * for an index within the core: the batch part of the counter for a linear
 * one, and none otherwise.
 *
 * @tparam CoreIndexing The index within the core.
 */
template <typename CoreIndexing>
using batch_indexing_of = typename std::conditional<
	std::is_same<CoreIndexing, linear_index_tag>::value,
	linear_index_tag,
	no_index_tag
>::type;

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
 * offsets add up to it. A multidimensional one is the position of an
 * element within the core, an operand of the core layout alone.
 */
class batched_core_layout_plan
{
public:
	/**
	 * @brief Plan the batch loop of an operation.
	 *
	 * @tparam CoreIndexing The index within the core: no_index_tag,
	 * linear_index_tag or multidimensional_index_tag.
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
	 * @param core_indexing Selects the index within the core.
	 * @pre There is an output, there is a core per input, and an input with a
	 * core of its own does not lead it with a run of axes and has its axes:
	 * the operation's rule guarantees all of it.
	 * @throws std::invalid_argument When an operand does not broadcast to
	 * the frame.
	 */
	template <typename CoreIndexing>
	batched_core_layout_plan(
		core_frame frame,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const core_dimensions_descriptor> input_cores,
		core_placement placement,
		span<const std::size_t> core_inputs,
		CoreIndexing core_indexing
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
	const core_frame& get_frame() const noexcept;

	/**
	 * @brief Get the layout over the batch axes.
	 *
	 * Its operands are the outputs, in order, followed by the inputs, in
	 * order, followed by the batch part of the counter when there is one.
	 *
	 * @return const joint_layout& The batch layout.
	 */
	const joint_layout& get_batch_layout() const noexcept;

	/**
	 * @brief Get the layout that walks the core of the outputs.
	 *
	 * Its operands are the outputs, in order, followed by the inputs
	 * carrying the core of the outputs, in order, followed by the core part
	 * of the counter or the index operands of the core when there are any.
	 *
	 * @return const joint_layout& The core layout.
	 */
	const joint_layout& get_core_layout() const noexcept;

	/**
	 * @brief Get the number of batch elements.
	 *
	 * @return std::size_t The product of the batch extents.
	 */
	std::size_t get_batch_count() const noexcept;

	/**
	 * @brief Get the number of elements in the core of the outputs.
	 *
	 * @return std::size_t The product of the core extents.
	 */
	std::size_t get_core_count() const noexcept;

	/**
	 * @brief Get the strides of an output along the core axes.
	 *
	 * @param output The index of the output.
	 * @return span<const std::ptrdiff_t> One stride per core axis of the
	 * frame, ascending.
	 */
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
	span<const std::size_t> get_input_core_extents(
		std::size_t input
	) const noexcept;

	/**
	 * @brief Get the strides of an input along its core.
	 *
	 * @param input The index of the input.
	 * @return span<const std::ptrdiff_t> One stride per axis of its core.
	 */
	span<const std::ptrdiff_t> get_input_core_strides(
		std::size_t input
	) const noexcept;

	/**
	 * @brief Get the core of an output.
	 *
	 * @param output The index of the output. Its core has at most three
	 * axes.
	 * @return operand_core Its core.
	 */
	operand_core get_output_core(std::size_t output) const noexcept;

	/**
	 * @brief Get the core of an input.
	 *
	 * @param input The index of the input. Its core has at most three axes.
	 * @return operand_core Its core.
	 */
	operand_core get_input_core(std::size_t input) const noexcept;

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

} // namespace cpu
} // namespace rexlib
