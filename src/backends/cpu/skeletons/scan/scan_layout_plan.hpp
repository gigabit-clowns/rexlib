// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/joint_layout.hpp>

#include <cstddef>

namespace rexlib
{

class operand_descriptor;

namespace cpu
{

/**
 * @brief The iteration of a scan along one axis.
 *
 * A scan computes every element of its result from the element before it
 * along the axis and from an element of its value. The elements at the
 * same position along the axis form a slab. Slab 0 is the seed, computed
 * from the value alone, and every other slab is computed from the slab
 * before it.
 *
 * The plan splits the other axes in two. The axes more local than the scan
 * axis, by the strides of the result, are the axes of a slab. The rest are
 * batch axes: the scan of a batch element does not depend on any other.
 * Slabs of few elements are not worth a loop each, so their axes are made
 * batch axes too, and each slab is then one element.
 */
class scan_layout_plan
{
public:
	/**
	 * @brief Plan a scan along an axis.
	 *
	 * @param output_descriptor Descriptor of the result.
	 * @param input_descriptor Descriptor of the value. It is broadcast to
	 * the extents of the result.
	 * @param axis The axis to scan along.
	 * @param minimum_slab_count The smallest number of elements a slab
	 * needs to hold for its axes not to be made batch axes.
	 *
	 * @throws std::invalid_argument When the value cannot be broadcast to
	 * the extents of the result.
	 * @throws std::out_of_range When the axis is not within the rank of the
	 * result.
	 */
	scan_layout_plan(
		const operand_descriptor &output_descriptor,
		const operand_descriptor &input_descriptor,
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
	 * Its operands are the result and the value.
	 *
	 * @return const joint_layout& The batch layout.
	 */
	const joint_layout& get_batch_layout() const noexcept;

	/**
	 * @brief Get the layout of the seed slab.
	 *
	 * Its operands are the result and the value. Each starts at zero: it
	 * displaces a pointer placed at the slab.
	 *
	 * @return const joint_layout& The seed layout.
	 */
	const joint_layout& get_seed_layout() const noexcept;

	/**
	 * @brief Get the layout of a slab that follows another.
	 *
	 * Its operands are the result, the result of the slab before and the
	 * value. Each starts at zero: it displaces a pointer placed at its
	 * slab.
	 *
	 * @return const joint_layout& The step layout.
	 */
	const joint_layout& get_step_layout() const noexcept;

	/**
	 * @brief Get the number of slabs: the extent of the scan axis.
	 *
	 * @return std::size_t The number of slabs.
	 */
	std::size_t get_scan_count() const noexcept;

	/**
	 * @brief Get the number of elements of a slab.
	 *
	 * @return std::size_t The number of elements. It is one when a slab has
	 * no axes.
	 */
	std::size_t get_slab_count() const noexcept;

	/**
	 * @brief Get the stride of the result along the scan axis.
	 *
	 * @return std::ptrdiff_t The stride, in elements.
	 */
	std::ptrdiff_t get_result_stride() const noexcept;

	/**
	 * @brief Get the stride of the value along the scan axis.
	 *
	 * @return std::ptrdiff_t The stride, in elements.
	 */
	std::ptrdiff_t get_value_stride() const noexcept;

private:
	joint_layout m_batch_layout;
	joint_layout m_seed_layout;
	joint_layout m_step_layout;
	std::size_t m_scan_count;
	std::size_t m_slab_count;
	std::ptrdiff_t m_result_stride;
	std::ptrdiff_t m_value_stride;
};

} // namespace cpu
} // namespace rexlib
