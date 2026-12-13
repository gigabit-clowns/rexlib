// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/flat_layout.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

struct launch_geometry;

/**
 * @brief Launch the scaling of complex elements by a real factor.
 *
 * Each part of each element is multiplied by the factor rounded to the
 * precision of the part, as pocketfft scales a transform on the CPU.
 *
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the elements of
 * @p layout.
 * @param layout Where the elements are: the destination's from
 * @p destination, then the source's from @p source.
 * @param destination The start of the destination's buffer.
 * @param source The start of the source's buffer. May be @p destination,
 * element for element.
 * @param factor The factor.
 *
 * @throws error If the launch fails.
 */
using fourier_scale_launcher = void (*)(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	void *destination,
	const void *source,
	double factor
);

/// The launchers of the scaling, by element type in the order of
/// numerical_type: complex_float32 and complex_float64, null for every other
/// type.
using fourier_scale_launch_table = std::array<
	fourier_scale_launcher,
	static_cast<std::size_t>(numerical_type::count)
>;

/// The launchers of the scaling.
extern const fourier_scale_launch_table fourier_scale_launchers;

} // namespace cuda
} // namespace rexlib
