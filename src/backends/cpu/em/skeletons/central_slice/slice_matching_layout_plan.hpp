// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Splits the operands of a slice matching into cores and batch
 * layouts.
 *
 * The inputs are the scores to add to, the images, the volumes, the
 * transforms, the shifts, and then the rest, which belong to an image. The
 * output is the scores. Every operand's trailing core axes are peeled off
 * raw, and the batch prefixes broadcast together into a frame.
 *
 * An axis of the frame is kept when the scores to add to have more than
 * one element along it, and reduced into them otherwise. The axes with
 * more than one element split into four groups:
 *
 * - the kept slices: the kept axes along which a volume or a transform
 *   steps;
 * - the reduced slices: the reduced axes along which one does;
 * - the images: the other axes along which an image or one of the rest
 *   steps;
 * - the shifts: the axes left.
 *
 * Each group has a layout. The layout of the kept slices places the
 * operands at their offsets, and the other three displace a pointer it has
 * placed. They hold, in order: the inputs, the output, the element index
 * and the index of each input.
 *
 * The elements of a kept slice are the scores it holds: the positions
 * along the kept axes of the images and of the shifts. The element layout
 * traverses them. The offsets of the element index in the layouts of the
 * images and of the shifts add up to the position of the element in that
 * traversal.
 *
 * The elements of an input are its positions along the axes it steps
 * along. The layout of an input traverses them. The offsets of the index
 * of an input in the four group layouts add up to the position of its
 * element in that traversal.
 *
 * Every layout traverses its axes in the order of the frame, the last one
 * fastest: the first dimension of a layout is the last of its axes.
 *
 * @see em::match_ctf_slices_operation
 */
class slice_matching_layout_plan
{
public:
	/**
	 * @brief Index of the scores to add to among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t score_input = 0;

	/**
	 * @brief Index of the images among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t image_input = 1;

	/**
	 * @brief Index of the volumes among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t volume_input = 2;

	/**
	 * @brief Index of the transforms among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t transform_input = 3;

	/**
	 * @brief Index of the shifts among the inputs.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t shift_input = 4;

	/**
	 * @brief Plan the operands of a matching.
	 *
	 * @param output_descriptors The scores, with no core axes.
	 * @param input_descriptors The inputs: the scores to add to, the
	 * images, the volumes, the transforms, the shifts and the rest.
	 * @param input_core_ranks The number of trailing core axes of each
	 * input.
	 *
	 * @throws std::invalid_argument When an operand has fewer axes than its
	 * core.
	 * @throws broadcast_error When the batch prefixes do not broadcast
	 * together.
	 */
	slice_matching_layout_plan(
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		span<const std::size_t> input_core_ranks
	);

	/**
	 * @brief Get the extent of a volume along each axis.
	 *
	 * @return std::size_t The extent N.
	 */
	std::size_t get_volume_extent() const noexcept;

	/**
	 * @brief Get the extent of a slice along each axis.
	 *
	 * @return std::size_t The extent n.
	 */
	std::size_t get_slice_extent() const noexcept;

	/**
	 * @brief Get the number of inputs.
	 *
	 * @return std::size_t The count.
	 */
	std::size_t get_input_count() const noexcept;

	/**
	 * @brief Get the core of an input.
	 *
	 * @param input Index of the input.
	 * @return const operand_core& The core.
	 */
	const operand_core& get_input_core(std::size_t input) const noexcept;

	/**
	 * @brief Get the layout of the kept slices.
	 *
	 * @return const joint_layout& The layout, with the operands at their
	 * offsets.
	 */
	const joint_layout& get_kept_slice_layout() const noexcept;

	/**
	 * @brief Get the layout of the reduced slices.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	const joint_layout& get_reduced_slice_layout() const noexcept;

	/**
	 * @brief Get the layout of the images.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	const joint_layout& get_image_layout() const noexcept;

	/**
	 * @brief Get the layout of the shifts.
	 *
	 * @return const joint_layout& The layout, with offsets of zero.
	 */
	const joint_layout& get_shift_layout() const noexcept;

	/**
	 * @brief Get the layout of the elements of a kept slice.
	 *
	 * @return const joint_layout& The scores to add to and then the output,
	 * with offsets of zero.
	 */
	const joint_layout& get_element_layout() const noexcept;

	/**
	 * @brief Get the layout of the elements of an input.
	 *
	 * @param input Index of the input.
	 * @return const joint_layout& The input alone, at its offset.
	 */
	const joint_layout& get_input_layout(std::size_t input) const noexcept;

	/**
	 * @brief Tell whether several images add to one score.
	 *
	 * @return bool True when the scores lack an axis of the images, or
	 * hold it with one element.
	 */
	bool reduces_images() const noexcept;

	/**
	 * @brief Get the position of the output in the group layouts.
	 *
	 * @return std::size_t The operand.
	 */
	std::size_t get_output_operand() const noexcept;

	/**
	 * @brief Get the position of the element index in the group layouts.
	 *
	 * @return std::size_t The operand.
	 */
	std::size_t get_element_operand() const noexcept;

	/**
	 * @brief Get the position of the index of an input in the group
	 * layouts.
	 *
	 * @param input Index of the input.
	 * @return std::size_t The operand.
	 */
	std::size_t get_index_operand(std::size_t input) const noexcept;

private:
	std::vector<operand_core> m_input_cores;
	joint_layout m_kept_slice_layout;
	joint_layout m_reduced_slice_layout;
	joint_layout m_image_layout;
	joint_layout m_shift_layout;
	joint_layout m_element_layout;
	std::vector<joint_layout> m_input_layouts;
	bool m_reduces_images;
};

} // namespace cpu
} // namespace rexlib
