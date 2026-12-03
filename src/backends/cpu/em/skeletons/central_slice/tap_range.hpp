// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The taps of a sample along one axis that land in a range of
 * voxels.
 *
 * A sample placed on its first voxel f reaches the voxels f + t for its
 * taps t. The range holds the taps in [begin, end).
 */
class tap_range
{
public:
	/**
	 * @brief Construct a range of taps.
	 *
	 * @param begin The first tap.
	 * @param end One past the last tap. A range with end at or below begin
	 * is empty.
	 */
	tap_range(std::ptrdiff_t begin, std::ptrdiff_t end) noexcept;

	/**
	 * @brief Clip the taps of a sample to a range of voxels.
	 *
	 * @param first The first voxel of the sample.
	 * @param count The number of taps of the sample.
	 * @param lower The lowest voxel of the range.
	 * @param upper The highest voxel of the range.
	 * @return tap_range The taps t in [0, count) with first + t in
	 * [lower, upper].
	 */
	static tap_range clip(
		std::ptrdiff_t first,
		std::ptrdiff_t count,
		std::ptrdiff_t lower,
		std::ptrdiff_t upper
	) noexcept;

	/**
	 * @brief Get the first tap.
	 *
	 * @return std::ptrdiff_t The tap.
	 */
	std::ptrdiff_t get_begin() const noexcept;

	/**
	 * @brief Get one past the last tap.
	 *
	 * @return std::ptrdiff_t The tap.
	 */
	std::ptrdiff_t get_end() const noexcept;

	/**
	 * @brief Check whether the range holds no tap.
	 *
	 * @return bool True when it is empty.
	 */
	bool is_empty() const noexcept;

private:
	std::ptrdiff_t m_begin;
	std::ptrdiff_t m_end;
};

} // namespace cpu
} // namespace rexlib

#include "tap_range.inl"
