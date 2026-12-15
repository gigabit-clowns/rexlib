// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "flat_layout.hpp"

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{

class joint_layout;

namespace cuda
{

/**
 * @brief A joint layout split into the axes a kernel walks and the axes the
 * host walks, one launch per position.
 *
 * The kernel walks the innermost @ref flat_layout::max_rank axes, so a layout
 * that has no more axes than that is one launch. Strides and offsets are in
 * bytes.
 */
class kernel_layout
{
public:
	/**
	 * @brief Split a joint layout.
	 *
	 * @param layout The joint layout, reordered and coalesced as it should be
	 * walked.
	 * @param element_sizes The size in bytes of the elements of each operand,
	 * as many as @p layout has operands.
	 *
	 * @throws std::invalid_argument If @p element_sizes does not have one
	 * size per operand.
	 */
	kernel_layout(
		const joint_layout &layout,
		span<const std::size_t> element_sizes
	);

	/**
	 * @brief Get the number of operands.
	 *
	 * @return std::size_t The number of operands.
	 */
	std::size_t get_number_of_operands() const noexcept;

	/**
	 * @brief Get the number of axes of the layout before it was split.
	 *
	 * @return std::size_t The number of axes.
	 */
	std::size_t get_rank() const noexcept;

	/**
	 * @brief Get the number of axes each launch walks.
	 *
	 * @return std::size_t The number of axes, at most
	 * @ref flat_layout::max_rank.
	 */
	std::size_t get_kernel_rank() const noexcept;

	/**
	 * @brief Get the number of elements each launch walks.
	 *
	 * @return std::uint64_t The number of elements.
	 */
	std::uint64_t get_kernel_element_count() const noexcept;

	/**
	 * @brief Get the number of elements of the layout.
	 *
	 * @return std::uint64_t The product of all the extents.
	 */
	std::uint64_t get_element_count() const noexcept;

	/**
	 * @brief Tell whether an operand's elements follow each other in memory,
	 * in the order the layout walks them.
	 *
	 * @param operand The operand.
	 * @param element_size The size in bytes of its elements.
	 * @return true At most one element, or one axis with a stride of one
	 * element.
	 * @return false Otherwise.
	 */
	bool is_dense(std::size_t operand, std::size_t element_size) const noexcept;

	/**
	 * @brief Get the same walk over an operand that is dense instead, from
	 * the start of its buffer.
	 *
	 * What a buffer staging the elements of an operand holds: element `i` of
	 * the walk, innermost axis first, at `i` times @p element_size bytes.
	 *
	 * @param operand The operand replaced.
	 * @param element_size The size in bytes of its elements.
	 * @return kernel_layout The layout, with every other operand as it was.
	 */
	kernel_layout with_dense_operand(
		std::size_t operand,
		std::size_t element_size
	) const;

	/**
	 * @brief Get the number of positions an operand takes over the layout.
	 *
	 * The positions are those along the axes on which the operand's stride is
	 * not zero: an operand broadcast along an axis takes one position along
	 * it.
	 *
	 * @param operand The operand.
	 * @return std::size_t The product of the extents of those axes, or zero
	 * if the layout has no elements.
	 */
	std::size_t get_packed_count(std::size_t operand) const noexcept;

	/**
	 * @brief Get where an operand is at one of its positions.
	 *
	 * The positions are numbered in the order the layout walks them,
	 * innermost axis first.
	 *
	 * @param operand The operand.
	 * @param index The position, below @ref get_packed_count.
	 * @return std::int64_t Bytes from the start of the operand's buffer.
	 */
	std::int64_t compute_packed_offset(
		std::size_t operand,
		std::size_t index
	) const noexcept;

	/**
	 * @brief Get the same walk over a buffer that holds one element per
	 * position of an operand instead, from the start of the buffer.
	 *
	 * Position `i`, as @ref compute_packed_offset numbers them, is at `i`
	 * times @p element_size bytes. The operand keeps a stride of zero along
	 * the axes it is broadcast along.
	 *
	 * @param operand The operand replaced.
	 * @param element_size The size in bytes of an element of the buffer.
	 * @return kernel_layout The layout, with every other operand as it was.
	 */
	kernel_layout with_packed_operand(
		std::size_t operand,
		std::size_t element_size
	) const;

	/**
	 * @brief Get the number of launches that walk the whole layout.
	 *
	 * @return std::size_t The product of the extents of the axes the host
	 * walks, or zero if the layout has no elements.
	 */
	std::size_t get_launch_count() const noexcept;

	/**
	 * @brief Get where an operand starts in one of the launches.
	 *
	 * @param operand The operand.
	 * @param launch The launch, below @ref get_launch_count.
	 * @return std::int64_t Bytes from the start of the operand's buffer.
	 */
	std::int64_t compute_offset(
		std::size_t operand,
		std::size_t launch
	) const noexcept;

	/**
	 * @brief Make the layout one of the launches walks.
	 *
	 * @tparam Operands Number of operands, as many as
	 * @ref get_number_of_operands.
	 * @param launch The launch, below @ref get_launch_count.
	 * @return flat_layout<Operands> The layout of the launch.
	 */
	template <std::size_t Operands>
	flat_layout<Operands> make_flat_layout(std::size_t launch) const noexcept;

	/**
	 * @brief Make the layout one of the launches walks over some of the
	 * operands, in an order of their own.
	 *
	 * @tparam Operands Number of operands of the layout made.
	 * @param launch The launch, below @ref get_launch_count.
	 * @param operands The operand of this layout that each operand of the
	 * one made is, each below @ref get_number_of_operands.
	 * @return flat_layout<Operands> The layout of the launch.
	 */
	template <std::size_t Operands>
	flat_layout<Operands> make_flat_layout(
		std::size_t launch,
		const std::array<std::size_t, Operands> &operands
	) const noexcept;

	/**
	 * @brief Get the stride of an operand along an axis.
	 *
	 * @param operand The operand.
	 * @param axis The axis, below @ref get_rank: the kernel's axes first,
	 * innermost first, then those the host walks.
	 * @return std::int64_t The stride, in bytes.
	 */
	std::int64_t get_stride(
		std::size_t operand,
		std::size_t axis
	) const noexcept;

private:
	std::size_t m_number_of_operands;
	std::size_t m_kernel_rank;
	std::size_t m_launch_count;
	std::vector<std::uint64_t> m_extents;
	std::vector<std::int64_t> m_offsets;

	/// One run of the strides of every axis per operand.
	std::vector<std::int64_t> m_strides;
};

template <std::size_t Operands>
flat_layout<Operands> kernel_layout::make_flat_layout(
	std::size_t launch
) const noexcept
{
	std::array<std::size_t, Operands> operands = {};
	for (std::size_t operand = 0; operand < Operands; ++operand)
	{
		operands[operand] = operand;
	}
	return make_flat_layout(launch, operands);
}

template <std::size_t Operands>
flat_layout<Operands> kernel_layout::make_flat_layout(
	std::size_t launch,
	const std::array<std::size_t, Operands> &operands
) const noexcept
{
	flat_layout<Operands> result;
	result.set_rank(m_kernel_rank);
	for (std::size_t axis = 0; axis < m_kernel_rank; ++axis)
	{
		result.set_extent(axis, m_extents[axis]);
	}

	for (std::size_t operand = 0; operand < Operands; ++operand)
	{
		const auto source = operands[operand];
		result.set_offset(operand, compute_offset(source, launch));
		for (std::size_t axis = 0; axis < m_kernel_rank; ++axis)
		{
			result.set_stride(operand, axis, get_stride(source, axis));
		}
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
