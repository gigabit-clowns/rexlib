// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief The window of nearest-neighbour gridding, at one sample.
 *
 * A sample is placed on the voxel nearest to it, with weight 1. A sample
 * halfway between two voxels goes to the one farther from 0, so that a
 * sample at -c mirrors the sample at c.
 *
 * It places one sample. How a run of them is placed is each backend's own.
 *
 * @see em::gridding_profile::box
 */
class box_window
{
public:
	/**
	 * @brief Get the number of voxels a sample is placed on.
	 *
	 * @return std::int32_t 1.
	 */
	REXLIB_PORTABLE_FUNCTION
	static constexpr std::int32_t get_tap_count() noexcept;

	/**
	 * @brief Get the voxel a sample is placed on.
	 *
	 * @tparam T The type of the position.
	 * @param coordinate The position of the sample along the axis, in
	 * voxels. Within the range of std::int32_t.
	 * @return std::int32_t The index of the nearest voxel.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	std::int32_t get_first_voxel(T coordinate) const noexcept;

	/**
	 * @brief Get the weight of a voxel of a sample.
	 *
	 * @tparam T The type of the position and the weight.
	 * @param first The voxel of the sample, from get_first_voxel().
	 * @param tap The tap, 0.
	 * @param coordinate The position of the sample.
	 * @return T 1.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	T get_weight(
		std::int32_t first,
		std::int32_t tap,
		T coordinate
	) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "box_window.inl"
