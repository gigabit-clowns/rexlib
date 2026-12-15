// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief The window of trilinear gridding, at one sample.
 *
 * A sample is placed on the two voxels around it: the one below receives
 * 1 - f and the one above f, where f is the fractional part of the
 * position.
 *
 * It places one sample. How a run of them is placed is each backend's own.
 *
 * @see em::gridding_profile::triangle
 */
class triangle_window
{
public:
	/**
	 * @brief Get the number of voxels a sample is placed on.
	 *
	 * @return std::int32_t 2.
	 */
	REXLIB_PORTABLE_FUNCTION
	static constexpr std::int32_t get_tap_count() noexcept;

	/**
	 * @brief Get the first voxel a sample is placed on.
	 *
	 * @tparam T The type of the position.
	 * @param coordinate The position of the sample along the axis, in
	 * voxels. Within the range of std::int32_t.
	 * @return std::int32_t The index of the voxel below the sample, its
	 * position rounded down.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	std::int32_t get_first_voxel(T coordinate) const noexcept;

	/**
	 * @brief Get the weight of a voxel of a sample.
	 *
	 * @tparam T The type of the position and the weight.
	 * @param first The first voxel of the sample, from get_first_voxel().
	 * @param tap The voxel: 0 for the one below, 1 for the one above.
	 * @param coordinate The position of the sample.
	 * @return T 1 - f for the voxel below and f for the one above, with
	 * f = coordinate - first.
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

#include "triangle_window.inl"
