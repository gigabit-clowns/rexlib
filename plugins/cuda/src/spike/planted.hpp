// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike, E7. Two bugs planted on purpose, one in the host code of a
// device translation unit and one in a kernel, to see which tool reports
// which.

#include <cstddef>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{
namespace spike
{

/**
 * @brief Write one element past a heap array, in host code of a `.cu`.
 *
 * @return int A value read back, so that the write is not optimized away.
 */
int planted_host_overflow(std::size_t count);

/**
 * @brief Launch a kernel that writes ten elements past its output.
 */
void planted_device_overflow(
	cudaStream_t stream,
	std::size_t count,
	int *result
);

} // namespace spike
} // namespace cuda
} // namespace rexlib
