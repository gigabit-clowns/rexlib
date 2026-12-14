// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "device_core.hpp"
#include "fast_divisor.hpp"

#include <rexlib/backends/portable/annotations.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The order in which a kernel walks the positions of a core: its
 * axes of more than one position, the closest in memory first.
 *
 * A kernel numbers the positions of the core in that order, from zero, and
 * turns a number back into the position along every axis of the core.
 *
 * Plain, so that a `.cpp` makes it and a `.cu` reads it.
 */
class core_walk
{
public:
	/// The position along every axis of a core, in the order of its axes.
	using position_type = std::array<std::uint32_t, device_core::max_rank>;

	/**
	 * @brief Get the number of positions of the core.
	 *
	 * @return std::uint32_t The product of the extents.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint32_t get_count() const noexcept
	{
		std::uint32_t count = 1;
		for (std::size_t step = 0; step < device_core::max_rank; ++step)
		{
			count *= m_steps[step].get_divisor();
		}
		return count;
	}

	/**
	 * @brief Get the position a number of the walk stands for.
	 *
	 * Every step divides, by one past @ref get_rank, and the position is
	 * indexed by constants only.
	 *
	 * @param number The number, below @ref get_count.
	 * @return position_type The position, zero along the axes of one
	 * position.
	 */
	REXLIB_PORTABLE_FUNCTION
	position_type get_position(std::uint32_t number) const noexcept
	{
		position_type position = {};
		for (std::size_t step = 0; step < device_core::max_rank; ++step)
		{
			const auto quotient = m_steps[step].divide(number);
			const auto coordinate =
				number - quotient * m_steps[step].get_divisor();
			number = quotient;
			for (std::size_t axis = 0; axis < device_core::max_rank; ++axis)
			{
				if (m_axes[step] == axis)
				{
					position[axis] += coordinate;
				}
			}
		}
		return position;
	}

	/**
	 * @brief Get the number of axes walked.
	 *
	 * @return std::size_t The number of axes of more than one position.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_rank() const noexcept
	{
		return m_rank;
	}

	/**
	 * @brief Get the axis of the core a step of the walk goes along.
	 *
	 * @param step The step, below @ref get_rank, the innermost first.
	 * @return std::size_t The axis, in the order of the axes of the core.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::size_t get_axis(std::size_t step) const noexcept
	{
		return m_axes[step];
	}

	/**
	 * @brief Get the number of positions along a step of the walk.
	 *
	 * @param step The step, below @ref get_rank.
	 * @return std::uint32_t The extent of its axis, more than one.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint32_t get_extent(std::size_t step) const noexcept
	{
		return m_steps[step].get_divisor();
	}

	/**
	 * @brief Add a step of the walk, outside those added before.
	 *
	 * @param axis The axis of the core, below @ref device_core::max_rank.
	 * @param extent Its number of positions.
	 */
	REXLIB_PORTABLE_FUNCTION
	void add_step(std::size_t axis, std::uint32_t extent) noexcept
	{
		m_axes[m_rank] = static_cast<std::uint32_t>(axis);
		m_steps[m_rank] = fast_divisor(extent);
		++m_rank;
	}

private:
	std::uint32_t m_rank = 0;
	std::array<std::uint32_t, device_core::max_rank> m_axes = {};
	std::array<fast_divisor, device_core::max_rank> m_steps = {};
};

/**
 * @brief Make the walk of a core in the order of its memory.
 *
 * The axes of one position are left out, and the others go innermost
 * first: by the magnitude of their stride, the later axis first between
 * equal strides.
 *
 * @param core The core.
 * @return core_walk The walk.
 * @throws std::invalid_argument If the core has 2^32 positions or more.
 */
core_walk make_core_walk(const device_core &core);

} // namespace cuda
} // namespace rexlib
