// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/device_core.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

class device_profile;

/**
 * @brief Issue the kernel that writes a volume into its prepared form.
 *
 * Each element of the @ref volume_texture, the voxel g of the full
 * spectrum, receives W(g) = V(g) exp(2 pi i g . C / N), C = (N / 2,
 * N / 2, N / 2) rounded down: V(g) read by
 * portable::find_stored_voxel, or 0 beyond N / 2. The factor is (-1)^(g_x
 * + g_y + g_z) for an even N, and for an odd N the entry m = (g_x + g_y +
 * g_z) C mod N of @p phases.
 *
 * @param stream The stream the kernel is issued on.
 * @param profile The profile of the device.
 * @param surface The surface of the volume's array.
 * @param volume The first element of the volume, on the device.
 * @param core The core of the volume, (N, N, N / 2 + 1), strides in bytes.
 * @param type complex_float32 or complex_float64.
 * @param phases For an odd N, the N factors exp(2 pi i m / N) of
 * @ref make_slice_volume_phases, on the device; unused for an even N.
 *
 * @throws std::invalid_argument If the prepared form has 2^32 elements or
 * more, or more blocks of a thread an element than a grid of the device
 * takes.
 * @throws error If the kernel could not be issued.
 */
void prepare_slice_volume(
	cudaStream_t stream,
	const device_profile &profile,
	cudaSurfaceObject_t surface,
	const void *volume,
	const device_core &core,
	numerical_type type,
	const double *phases
);

/**
 * @brief Make the phase factors of the prepared form of an odd extent.
 *
 * @param extent The extent N of the volume. Positive.
 * @return std::vector<double> The real and the imaginary part of exp(2 pi
 * i m / N) for every m in [0, N), in turn.
 */
std::vector<double> make_slice_volume_phases(std::size_t extent);

} // namespace cuda
} // namespace rexlib
