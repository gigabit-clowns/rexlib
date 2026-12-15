// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

/**
 * @brief Splits the operands of a slice insertion into cores and batch
 * layouts.
 *
 * The inputs are the two accumulators, the slices and the rest. The
 * outputs are the accumulators. Every operand's trailing core axes are
 * peeled off raw, and the batch prefixes broadcast together into a frame.
 *
 * An axis of the frame is kept when the first accumulator has more than
 * one element along it, and reduced into the accumulators otherwise. Each
 * kept element is one pair of accumulators. The reduced axes with more
 * than one element split into three groups:
 *
 * - the slices: the axes along which a transform steps;
 * - the images: the other axes along which an input steps that does not
 *   belong to a shift;
 * - the shifts: the axes left.
 *
 * So the images of a slice share its transform, and the shifts of an image
 * share everything but what belongs to a shift.
 *
 * Each group has a layout. The kept layout holds the inputs and then the
 * outputs, at their offsets. The other three hold the inputs with an
 * offset of zero, displacing a pointer the kept layout has placed.
 *
 * Every layout traverses its axes in the order of the frame, the last one
 * fastest: the first dimension of a layout is the last of its axes.
 *
 * An axis of extent 0 empties its group: the kept group when the first
 * accumulator is empty along it, and the slices otherwise, so that an
 * insertion of no slice reads none.
 *
 * The core of an operand is kept as its extents and strides, which a
 * backend makes a core of its own from.
 *
 * @see em::insert_slices_operation
 */
class slice_insertion_layout_plan
{
public:
	/**
	 * @brief Plan the operands of an insertion.
	 *
	 * @param output_descriptors The two accumulated outputs.
	 * @param input_descriptors The inputs: the two accumulators, the slices
	 * and the rest.
	 * @param input_core_ranks The number of trailing core axes of each
	 * input. An output has those of its accumulator.
	 * @param transform_input Index of the transforms among the inputs.
	 * @param shift_inputs Indices of the inputs that belong to a shift.
	 *
	 * @throws std::invalid_argument When an operand has fewer axes than its
	 * core.
	 * @throws broadcast_error When the batch prefixes do not broadcast
	 * together.
	 */
	REXLIB_API
	slice_insertion_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const std::size_t> input_core_ranks,
		std::size_t transform_input,
		span<const std::size_t> shift_inputs
	);

	/**
	 * @brief Get the extent of the volume along each axis.
	 *
	 * @return std::size_t The extent N.
	 */
	REXLIB_API
	std::size_t get_volume_extent() const noexcept;

	/**
	 * @brief Get the extent of a slice along each axis.
	 *
	 * @return std::size_t The extent n.
	 */
	REXLIB_API
	std::size_t get_slice_extent() const noexcept;

	/**
	 * @brief Get the extents of the core of an output.
	 *
	 * @param output Index of the output.
	 * @return span<const std::size_t> One extent per axis of its core.
	 */
	REXLIB_API
	span<const std::size_t> get_output_core_extents(
		std::size_t output
	) const noexcept;

	/**
	 * @brief Get the strides of the core of an output.
	 *
	 * @param output Index of the output.
	 * @return span<const std::ptrdiff_t> One stride per axis of its core.
	 */
	REXLIB_API
	span<const std::ptrdiff_t> get_output_core_strides(
		std::size_t output
	) const noexcept;

	/**
	 * @brief Get the extents of the core of an input.
	 *
	 * @param input Index of the input.
	 * @return span<const std::size_t> One extent per axis of its core.
	 */
	REXLIB_API
	span<const std::size_t> get_input_core_extents(
		std::size_t input
	) const noexcept;

	/**
	 * @brief Get the strides of the core of an input.
	 *
	 * @param input Index of the input.
	 * @return span<const std::ptrdiff_t> One stride per axis of its core.
	 */
	REXLIB_API
	span<const std::ptrdiff_t> get_input_core_strides(
		std::size_t input
	) const noexcept;

	/**
	 * @brief Get the layout of the kept axes.
	 *
	 * @return const joint_layout& The inputs, then the outputs, at their
	 * offsets.
	 */
	REXLIB_API
	const joint_layout& get_kept_layout() const noexcept;

	/**
	 * @brief Get the layout of the slices.
	 *
	 * @return const joint_layout& The inputs, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_slice_layout() const noexcept;

	/**
	 * @brief Get the layout of the images.
	 *
	 * @return const joint_layout& The inputs, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_image_layout() const noexcept;

	/**
	 * @brief Get the layout of the shifts.
	 *
	 * @return const joint_layout& The inputs, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_shift_layout() const noexcept;

	/**
	 * @brief Get the number of kept elements.
	 *
	 * @return std::size_t The count. 0 when its group is empty.
	 */
	REXLIB_API
	std::size_t get_kept_count() const noexcept;

	/**
	 * @brief Get the number of slices of a kept element.
	 *
	 * @return std::size_t The count. 0 when its group is empty.
	 */
	REXLIB_API
	std::size_t get_slice_count() const noexcept;

	/**
	 * @brief Get the number of images of a slice.
	 *
	 * @return std::size_t The count. 0 when its group is empty.
	 */
	REXLIB_API
	std::size_t get_image_count() const noexcept;

	/**
	 * @brief Get the number of shifts of an image.
	 *
	 * @return std::size_t The count. 0 when its group is empty.
	 */
	REXLIB_API
	std::size_t get_shift_count() const noexcept;

	/**
	 * @brief Check whether an output has the layout of its accumulator.
	 *
	 * An output with the layout of its accumulator, over the same storage,
	 * is the accumulator updated in place.
	 *
	 * @param output Index of the output.
	 * @return bool True when the layouts are equal.
	 */
	REXLIB_API
	bool output_matches_accumulator(std::size_t output) const noexcept;

private:
	std::size_t m_volume_extent;
	std::size_t m_slice_extent;
	std::vector<std::vector<std::size_t>> m_output_core_extents;
	std::vector<std::vector<std::ptrdiff_t>> m_output_core_strides;
	std::vector<std::vector<std::size_t>> m_input_core_extents;
	std::vector<std::vector<std::ptrdiff_t>> m_input_core_strides;
	joint_layout m_kept_layout;
	joint_layout m_slice_layout;
	joint_layout m_image_layout;
	joint_layout m_shift_layout;
	std::size_t m_kept_count;
	std::size_t m_slice_count;
	std::size_t m_image_count;
	std::size_t m_shift_count;
	std::vector<bool> m_output_matches_accumulator;
};

} // namespace rexlib
