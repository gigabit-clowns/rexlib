// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../config.hpp"

#include <rexlib/backends/portable/annotations.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The layout a kernel walks: the extents of the space and, for each
 * operand, where its first element is and how far apart its elements are, in
 * bytes.
 *
 * Axis 0 is the innermost. It holds at most @ref max_rank axes, so that it can
 * be passed by value to a kernel.
 *
 * Plain, so that a `.cpp` makes it and a `.cu` reads it.
 *
 * @tparam Operands Number of operands.
 */
template <std::size_t Operands>
class flat_layout
{
public:
	/// Most axes a kernel is handed.
	static constexpr std::size_t max_rank = REXLIB_CUDA_MAX_KERNEL_RANK;

	/**
	 * @brief Get the number of axes.
	 *
	 * @return std::size_t The number of axes. Zero for a single element.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_rank() const noexcept
	{
		return m_rank;
	}

	/**
	 * @brief Get the number of positions along an axis.
	 *
	 * @param axis The axis, below @ref get_rank.
	 * @return std::uint64_t The extent of the axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_extent(std::size_t axis) const noexcept
	{
		return m_extents[axis];
	}

	/**
	 * @brief Get the number of elements in the space.
	 *
	 * @return std::uint64_t The product of the extents. One for rank zero.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t get_element_count() const noexcept
	{
		std::uint64_t count = 1;
		for (std::size_t axis = 0; axis < m_rank; ++axis)
		{
			count *= m_extents[axis];
		}

		return count;
	}

	/**
	 * @brief Get where the first element of an operand is.
	 *
	 * @param operand The operand.
	 * @return std::int64_t Bytes from the start of its buffer.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int64_t get_offset(std::size_t operand) const noexcept
	{
		return m_offsets[operand];
	}

	/**
	 * @brief Get how far apart the elements of an operand are along an axis.
	 *
	 * @param operand The operand.
	 * @param axis The axis, below @ref get_rank.
	 * @return std::int64_t The stride, in bytes. Zero where the operand is
	 * broadcast, negative where it is reversed.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int64_t get_stride(std::size_t operand, std::size_t axis) const noexcept
	{
		return m_strides[operand][axis];
	}

	/**
	 * @brief Set the number of axes.
	 *
	 * @param rank The number of axes, at most @ref max_rank.
	 */
	REXLIB_PORTABLE_FUNCTION
	void set_rank(std::size_t rank) noexcept
	{
		m_rank = rank;
	}

	/**
	 * @brief Set the number of positions along an axis.
	 *
	 * @param axis The axis, below @ref max_rank.
	 * @param extent The extent of the axis.
	 */
	REXLIB_PORTABLE_FUNCTION
	void set_extent(std::size_t axis, std::uint64_t extent) noexcept
	{
		m_extents[axis] = extent;
	}

	/**
	 * @brief Set where the first element of an operand is.
	 *
	 * @param operand The operand.
	 * @param offset Bytes from the start of its buffer.
	 */
	REXLIB_PORTABLE_FUNCTION
	void set_offset(std::size_t operand, std::int64_t offset) noexcept
	{
		m_offsets[operand] = offset;
	}

	/**
	 * @brief Set how far apart the elements of an operand are along an axis.
	 *
	 * @param operand The operand.
	 * @param axis The axis, below @ref max_rank.
	 * @param stride The stride, in bytes.
	 */
	REXLIB_PORTABLE_FUNCTION
	void set_stride(
		std::size_t operand,
		std::size_t axis,
		std::int64_t stride
	) noexcept
	{
		m_strides[operand][axis] = stride;
	}

private:
	std::size_t m_rank = 0;
	std::array<std::uint64_t, max_rank> m_extents = {};
	std::array<std::int64_t, Operands> m_offsets = {};
	std::array<std::array<std::int64_t, max_rank>, Operands> m_strides = {};
};

} // namespace cuda
} // namespace rexlib
