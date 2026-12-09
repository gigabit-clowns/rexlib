// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../loops/flat_layout.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

struct launch_geometry;

/// The bytes of the value a fill writes, enough for the largest element.
using fill_value = std::array<std::uint64_t, 2>;

/**
 * @brief Launch a fill of the elements of one size.
 *
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, sized for the elements of
 * @p layout.
 * @param layout Where the elements are, from @p data.
 * @param data The start of the buffer, reachable from the device.
 * @param value The bytes written to each element, from the first.
 *
 * @throws error If the launch fails.
 */
using fill_launcher = void (*)(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<1> &layout,
	void *data,
	const fill_value &value
);

/// One launcher per element size, 1, 2, 4, 8 and 16 bytes in that order.
using fill_launch_table = std::array<fill_launcher, 5>;

/// The launchers of a fill.
extern const fill_launch_table fill_launchers;

} // namespace cuda
} // namespace rexlib
