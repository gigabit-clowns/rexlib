// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace em
{

/**
 * @brief Derive the factors that a backend multiplies the elements along
 * one axis of a volume by to correct them for gridding.
 *
 * The factor of the index i is 1 / F((i - m / 2) / M), with m / 2 rounded
 * down, where F is the Fourier transform of the one-dimensional window,
 * scaled to 1 at the frequency 0, as correct_gridding_3d_operation defines
 * it, computed in double precision. Where F is 0, the factor is infinite.
 *
 * @param window The gridding window.
 * @param grid_extent The extent M of the grid the frequencies are measured
 * on, in voxels. Not zero.
 * @param extent The extent m of the axis.
 * @return std::vector<double> The m factors, in the order of the indices.
 *
 * @see correct_gridding_3d_operation
 */
REXLIB_API
std::vector<double> make_gridding_correction_factors(
	const gridding_window &window,
	std::size_t grid_extent,
	std::size_t extent
);

} // namespace em
} // namespace rexlib
