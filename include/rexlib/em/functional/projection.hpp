// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <cstddef>

namespace rexlib
{

class execution_context;

namespace em
{

/**
 * @brief Extract the spectra of projections from the spectrum of a volume.
 *
 * @param volume The half spectrum of the volume, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from the volume to each projection.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param extent The number of pixels n along each axis of a projection.
 * @param window The window that weighs the voxels around a sample.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The half spectra of the projections, with the core axes
 * (n, n / 2 + 1) after the broadcast batch axes of the inputs.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see extract_slices_operation
 */
REXLIB_API
array extract_slices(
	const_array_ref volume,
	const_array_ref transforms,
	const_array_ref radial_weights,
	std::size_t extent,
	const gridding_window &window,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Extract the spectra of projections from the spectrum of a volume,
 * with the voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param volume The half spectrum of the volume, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from the volume to each projection.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param extent The number of pixels n along each axis of a projection.
 * @param window The window that weighs the voxels around a sample.
 * @param precision How exactly the window weighs them.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The half spectra of the projections, with the core axes
 * (n, n / 2 + 1) after the broadcast batch axes of the inputs.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see extract_slices_operation
 */
REXLIB_API
array extract_slices(
	const_array_ref volume,
	const_array_ref transforms,
	const_array_ref radial_weights,
	std::size_t extent,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *out = nullptr
);

} // namespace em
} // namespace rexlib
