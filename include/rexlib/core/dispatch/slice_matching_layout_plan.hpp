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
 * @brief Splits the operands of a slice matching into cores and batch
 * layouts.
 *
 * The first inputs, as many as the outputs, are the accumulators: an
 * output is its accumulator plus what the matching adds, and has its core.
 * Among the other inputs are the images, the volumes, the transforms and
 * those that belong to a shift. The rest belong to an image. Every
 * operand's trailing core axes are peeled off raw, and the batch prefixes
 * broadcast together into a frame.
 *
 * An axis of the frame is kept when the first accumulator has more than
 * one element along it, or none, and reduced into the accumulators
 * otherwise. The axes with other than one element split into four groups:
 *
 * - the kept slices: the kept axes along which a volume or a transform
 *   steps;
 * - the reduced slices: the reduced axes along which one does;
 * - the images: the other axes along which an image or one of the rest
 *   steps;
 * - the shifts: the axes left.
 *
 * An axis without elements is among the slices, whatever steps along it:
 * a batch without hypotheses has no kept slice, when it has no
 * accumulator either, or kept slices without a reduced one, whose
 * accumulators nothing is added to.
 *
 * Each group has a layout. The layout of the kept slices places the
 * operands at their offsets, and the other three displace a pointer it has
 * placed. They hold, in order: the inputs, the outputs, the element index
 * and the index of each input.
 *
 * The elements of a kept slice are the positions it holds along the kept
 * axes of the images and of the shifts. The element layout traverses them.
 * The offsets of the element index in the layouts of the images and of the
 * shifts add up to the position of the element in that traversal.
 *
 * The elements of an input are its positions along the axes it steps
 * along, and it has none if it has none along an axis. The layout of an
 * input traverses them. The offsets of the index
 * of an input in the four group layouts add up to the position of its
 * element in that traversal.
 *
 * Every layout traverses its axes in the order of the frame, the last one
 * fastest: the first dimension of a layout is the last of its axes.
 *
 * The core of an operand is kept as its extents and strides, which a
 * backend makes a core of its own from.
 *
 * @see em::match_ctf_slices_likelihood_operation
 */
class slice_matching_layout_plan
{
public:
	/**
	 * @brief Plan the operands of a matching.
	 *
	 * @param output_descriptors The outputs. At least one.
	 * @param input_descriptors The inputs, the accumulators first.
	 * @param input_core_ranks The number of trailing core axes of each
	 * input. An output has those of its accumulator.
	 * @param image_input Index of the images among the inputs.
	 * @param volume_input Index of the volumes among the inputs.
	 * @param transform_input Index of the transforms among the inputs.
	 * @param shift_inputs Indices of the inputs that belong to a shift. An
	 * accumulator may be among them.
	 *
	 * @throws std::invalid_argument When an operand has fewer axes than its
	 * core.
	 * @throws broadcast_error When the batch prefixes do not broadcast
	 * together.
	 */
	REXLIB_API
	slice_matching_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const std::size_t> input_core_ranks,
		std::size_t image_input,
		std::size_t volume_input,
		std::size_t transform_input,
		span<const std::size_t> shift_inputs
	);

	/**
	 * @brief Get the extent of a volume along each axis.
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
	 * @brief Get the number of inputs.
	 *
	 * @return std::size_t The count.
	 */
	REXLIB_API
	std::size_t get_input_count() const noexcept;

	/**
	 * @brief Get the number of outputs.
	 *
	 * @return std::size_t The count.
	 */
	REXLIB_API
	std::size_t get_output_count() const noexcept;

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
	 * @brief Get the number of samples the outputs hold per element.
	 *
	 * @return std::size_t The samples of the cores of the outputs, added
	 * up.
	 */
	REXLIB_API
	std::size_t get_element_size() const noexcept;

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
	 * @brief Get the layout of the kept slices.
	 *
	 * @return const joint_layout& The layout, with the operands at their
	 * offsets.
	 */
	REXLIB_API
	const joint_layout& get_kept_slice_layout() const noexcept;

	/**
	 * @brief Get the layout of the reduced slices.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_reduced_slice_layout() const noexcept;

	/**
	 * @brief Get the layout of the images.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_image_layout() const noexcept;

	/**
	 * @brief Get the layout of the shifts.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_shift_layout() const noexcept;

	/**
	 * @brief Get the layout of the elements of a kept slice.
	 *
	 * @return const joint_layout& The accumulators and then the outputs,
	 * with offsets of zero.
	 */
	REXLIB_API
	const joint_layout& get_element_layout() const noexcept;

	/**
	 * @brief Get the layout of the elements of an input.
	 *
	 * @param input Index of the input.
	 * @return const joint_layout& The input alone, at its offset.
	 */
	REXLIB_API
	const joint_layout& get_input_layout(std::size_t input) const noexcept;

	/**
	 * @brief Tell whether several images add to one element.
	 *
	 * @return bool True when the accumulators lack an axis of the images,
	 * or hold it with one element.
	 */
	REXLIB_API
	bool reduces_images() const noexcept;

	/**
	 * @brief Get the position of an output in the group layouts.
	 *
	 * @param output Index of the output.
	 * @return std::size_t The operand.
	 */
	REXLIB_API
	std::size_t get_output_operand(std::size_t output) const noexcept;

	/**
	 * @brief Get the position of the element index in the group layouts.
	 *
	 * @return std::size_t The operand.
	 */
	REXLIB_API
	std::size_t get_element_operand() const noexcept;

	/**
	 * @brief Get the position of the index of an input in the group
	 * layouts.
	 *
	 * @param input Index of the input.
	 * @return std::size_t The operand.
	 */
	REXLIB_API
	std::size_t get_index_operand(std::size_t input) const noexcept;

private:
	std::vector<std::vector<std::size_t>> m_input_core_extents;
	std::vector<std::vector<std::ptrdiff_t>> m_input_core_strides;
	std::vector<std::vector<std::size_t>> m_output_core_extents;
	std::vector<std::vector<std::ptrdiff_t>> m_output_core_strides;
	std::size_t m_element_size;
	std::size_t m_volume_extent;
	std::size_t m_slice_extent;
	joint_layout m_kept_slice_layout;
	joint_layout m_reduced_slice_layout;
	joint_layout m_image_layout;
	joint_layout m_shift_layout;
	joint_layout m_element_layout;
	std::vector<joint_layout> m_input_layouts;
	bool m_reduces_images;
};

} // namespace rexlib
