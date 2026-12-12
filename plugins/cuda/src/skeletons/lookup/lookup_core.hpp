// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../config.hpp"

#include <rexlib/backends/portable/annotations.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The core of an input that a kernel looks up: the extents of its
 * axes and how far apart its elements are along each, in bytes.
 *
 * A kernel finds the first element of the core where it finds the element
 * of any other operand, and steps from there along the axes of the core.
 * An input that carries the core of the outputs has a core without axes.
 *
 * Plain, so that a `.cpp` makes it and a `.cu` reads it.
 */
class lookup_core
{
public:
	/// Most axes of a core.
	static constexpr std::size_t max_rank = REXLIB_CUDA_MAX_LOOKUP_CORE_RANK;

	/**
	 * @brief Get the number of axes.
	 *
	 * @return std::size_t The number of axes, at most @ref max_rank.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_rank() const noexcept
	{
		return m_rank;
	}

	/**
	 * @brief Get the number of positions along an axis.
	 *
	 * @param axis The axis, below @ref get_rank, in the order of the axes of
	 * the input.
	 * @return std::int64_t The extent of the axis, at least one.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int64_t get_extent(std::size_t axis) const noexcept
	{
		return m_extents[axis];
	}

	/**
	 * @brief Get how far apart the elements are along an axis.
	 *
	 * @param axis The axis, below @ref get_rank.
	 * @return std::int64_t The stride, in bytes.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::int64_t get_stride(std::size_t axis) const noexcept
	{
		return m_strides[axis];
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
	 * @brief Set an axis.
	 *
	 * @param axis The axis, below @ref max_rank.
	 * @param extent The number of positions along it.
	 * @param stride How far apart the elements are along it, in bytes.
	 */
	REXLIB_PORTABLE_FUNCTION
	void set_axis(
		std::size_t axis,
		std::int64_t extent,
		std::int64_t stride
	) noexcept
	{
		m_extents[axis] = extent;
		m_strides[axis] = stride;
	}

private:
	std::size_t m_rank = 0;
	std::array<std::int64_t, max_rank> m_extents = {};
	std::array<std::int64_t, max_rank> m_strides = {};
};

} // namespace cuda
} // namespace rexlib
