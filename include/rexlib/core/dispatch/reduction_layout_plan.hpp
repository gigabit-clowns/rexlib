// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief The traversal of a reduction, split into the axes that survive
 * and the axes being folded away.
 *
 * A reduction folds the elements of its inputs along some axes of the space
 * they broadcast to, and writes one element of each output per position of
 * the other axes. The plan expresses that as two layouts:
 *
 * - The kept layout runs over the axes that survive. It holds every input,
 *   placed at its offset, and then every output.
 * - The reduced layout runs over the axes being folded. It holds every input
 *   as a displacement from where the kept layout placed it, with an offset
 *   of zero, and then the counters a backend asked for.
 *
 * Each layout is reordered and coalesced on its own, the inputs first, so
 * that they decide the order its axes are walked in. A counter is a
 * @ref make_counter_layout over some of the reduced axes: its offset is the
 * position of the element along them, whatever order they are walked in.
 */
class reduction_layout_plan
{
public:
	/**
	 * @brief Plan the traversal of a reduction.
	 *
	 * @param output_descriptors The outputs. Each has the extents of the
	 * kept axes, or, with @p keep_dimensions, the rank of the space with
	 * one element along each reduced axis.
	 * @param input_descriptors The inputs, at least one. They broadcast
	 * together to the space of the reduction.
	 * @param axes The reduced axes of that space, in any order. An axis
	 * named twice is reduced once.
	 * @param keep_dimensions Whether the outputs keep the reduced axes.
	 * @param counters The axes each counter counts, ascending, every one
	 * a reduced axis. The counters are added to the reduced layout after
	 * the inputs, in this order.
	 * @throws std::invalid_argument When there is no input, when an
	 * output does not have the rank the reduction gives it, or when a
	 * counter counts an axis that is not reduced, out of order, or twice.
	 * @throws broadcast_error When the inputs do not broadcast together.
	 * @throws std::out_of_range When a reduced axis is not within the rank
	 * of the space.
	 */
	REXLIB_API
	reduction_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const std::size_t> axes,
		bool keep_dimensions,
		span<const std::vector<std::size_t>> counters =
			span<const std::vector<std::size_t>>()
	);

	/**
	 * @brief Plan the traversal of a reduction over the layouts of its
	 * operands.
	 *
	 * What the overload over descriptors plans, for operands that need not
	 * be arrays of a numerical type, such as statistics a backend keeps of
	 * its own.
	 *
	 * @param output_layouts The layouts of the outputs, as the overload
	 * over descriptors takes them.
	 * @param input_layouts The layouts of the inputs, at least one.
	 * @param axes The reduced axes of the space of the inputs.
	 * @param keep_dimensions Whether the outputs keep the reduced axes.
	 * @param counters The axes each counter counts.
	 * @throws std::invalid_argument As the overload over descriptors.
	 * @throws broadcast_error When the inputs do not broadcast together.
	 * @throws std::out_of_range When a reduced axis is not within the rank
	 * of the space.
	 */
	REXLIB_API
	reduction_layout_plan(
		span<const strided_layout> output_layouts,
		span<const strided_layout> input_layouts,
		span<const std::size_t> axes,
		bool keep_dimensions,
		span<const std::vector<std::size_t>> counters =
			span<const std::vector<std::size_t>>()
	);

	reduction_layout_plan(const reduction_layout_plan &other) = delete;
	reduction_layout_plan(reduction_layout_plan &&other) noexcept = default;
	~reduction_layout_plan() = default;

	reduction_layout_plan&
	operator=(const reduction_layout_plan &other) = delete;
	reduction_layout_plan&
	operator=(reduction_layout_plan &&other) noexcept = default;

	/**
	 * @brief Get the layout over the axes that survive.
	 *
	 * @return const joint_layout& The inputs, then the outputs.
	 */
	REXLIB_API
	const joint_layout& get_kept_layout() const noexcept;

	/**
	 * @brief Get the layout over the axes being folded.
	 *
	 * @return const joint_layout& The inputs, displaced, then the counters.
	 */
	REXLIB_API
	const joint_layout& get_reduced_layout() const noexcept;

	/**
	 * @brief Get the number of elements folded into each output element.
	 *
	 * @return std::size_t The element count of the reduced layout.
	 */
	REXLIB_API
	std::size_t get_reduction_count() const noexcept;

private:
	joint_layout m_kept_layout;
	joint_layout m_reduced_layout;
	std::size_t m_reduction_count;
};

} // namespace rexlib
