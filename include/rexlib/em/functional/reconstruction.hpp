// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{

class execution_context;

namespace em
{

/**
 * @brief Insert the spectra of projections into the spectrum of a volume.
 *
 * Pass the accumulators as @p numerator_out and @p denominator_out to
 * update them in place.
 *
 * @param numerator The complex accumulator of the slices, with the core
 * axes (N, N, N / 2 + 1).
 * @param denominator The real accumulator of the weights, with the core
 * axes (N, N, N / 2 + 1).
 * @param slices The half spectra of the projections, with the core axes
 * (n, n / 2 + 1).
 * @param transforms The 3x4 transforms from the volume to each projection.
 * @param shifts The in-plane translations (x, y) added to those of the
 * transforms, in pixels, with the core axis (2).
 * @param weights The real weight of each slice. A slice whose weight is
 * 0 is not read.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that spreads a sample over the voxels.
 * @param context The execution context used for dispatching.
 * @param numerator_out Optional output parameter to be re-used for the
 * numerator.
 * @param denominator_out Optional output parameter to be re-used for the
 * denominator.
 * @return std::pair<array, array> The numerator and the denominator.
 *
 * @see insert_slices_operation
 */
REXLIB_API
std::pair<array, array> insert_slices(
	const_array_ref numerator,
	const_array_ref denominator,
	const_array_ref slices,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *numerator_out = nullptr,
	array *denominator_out = nullptr
);

/**
 * @brief Insert the spectra of projections into the spectrum of a volume,
 * with a denominator weight per frequency.
 *
 * Pass the accumulators as @p numerator_out and @p denominator_out to
 * update them in place.
 *
 * @param numerator The complex accumulator of the slices, with the core
 * axes (N, N, N / 2 + 1).
 * @param denominator The real accumulator of the weights, with the core
 * axes (N, N, N / 2 + 1).
 * @param slices The half spectra of the projections, with the core axes
 * (n, n / 2 + 1).
 * @param spectrum_weights The real denominator weight of each frequency
 * of the slices, with the core axes (n, n / 2 + 1).
 * @param transforms The 3x4 transforms from the volume to each projection.
 * @param shifts The in-plane translations (x, y) added to those of the
 * transforms, in pixels, with the core axis (2).
 * @param weights The real weight of each slice. A slice whose weight is
 * 0 is not read.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that spreads a sample over the voxels.
 * @param context The execution context used for dispatching.
 * @param numerator_out Optional output parameter to be re-used for the
 * numerator.
 * @param denominator_out Optional output parameter to be re-used for the
 * denominator.
 * @return std::pair<array, array> The numerator and the denominator.
 *
 * @see insert_weighted_slices_operation
 */
REXLIB_API
std::pair<array, array> insert_weighted_slices(
	const_array_ref numerator,
	const_array_ref denominator,
	const_array_ref slices,
	const_array_ref spectrum_weights,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *numerator_out = nullptr,
	array *denominator_out = nullptr
);

/**
 * @brief Insert the spectra of projections into the spectrum of a volume,
 * weighted by their contrast transfer function.
 *
 * Pass the accumulators as @p numerator_out and @p denominator_out to
 * update them in place.
 *
 * @param numerator The complex accumulator of the slices, with the core
 * axes (N, N, N / 2 + 1).
 * @param denominator The real accumulator of the weights, with the core
 * axes (N, N, N / 2 + 1).
 * @param slices The half spectra of the projections, with the core axes
 * (n, n / 2 + 1).
 * @param transforms The 3x4 transforms from the volume to each projection.
 * @param shifts The in-plane translations (x, y) added to those of the
 * transforms, in pixels, with the core axis (2).
 * @param ctf The defocus along and across the astigmatism, in angstroms,
 * the angle of the astigmatism and the phase shift, in radians, of each
 * projection, with the core axis (4).
 * @param weights The real weight of each slice. A slice whose weight is
 * 0 is not read.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that spreads a sample over the voxels.
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel of the projections, in angstroms.
 * @param context The execution context used for dispatching.
 * @param numerator_out Optional output parameter to be re-used for the
 * numerator.
 * @param denominator_out Optional output parameter to be re-used for the
 * denominator.
 * @return std::pair<array, array> The numerator and the denominator.
 *
 * @throws std::invalid_argument When the pixel size is not finite and
 * positive.
 *
 * @see insert_ctf_slices_operation
 */
REXLIB_API
std::pair<array, array> insert_ctf_slices(
	const_array_ref numerator,
	const_array_ref denominator,
	const_array_ref slices,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	const execution_context &context,
	array *numerator_out = nullptr,
	array *denominator_out = nullptr
);

/**
 * @brief Divide volumes by the Fourier transform of a gridding window.
 *
 * @param volume The volumes, with the core axes (n_z, n_y, n_x).
 * @param window The gridding window.
 * @param grid_extent The extent of the grid the frequencies are measured
 * on, in voxels.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The corrected volumes, of the shape of @p volume.
 *
 * @throws std::invalid_argument When @p grid_extent is zero.
 *
 * @see correct_gridding_3d_operation
 */
REXLIB_API
array correct_gridding_3d(
	const_array_ref volume,
	const gridding_window &window,
	std::size_t grid_extent,
	const execution_context &context,
	array *out = nullptr
);

} // namespace em
} // namespace rexlib
