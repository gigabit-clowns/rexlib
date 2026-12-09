// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Issue a kernel that sums some integers slowly, one at a time, and
 * writes what it saw.
 *
 * Slow enough that whatever is issued after it, if it did not wait, would
 * run while the kernel still reads.
 *
 * @param stream The stream.
 * @param values The integers, reachable from the device.
 * @param count Number of integers.
 * @param sum Where the sum goes, in device memory.
 */
void issue_slow_sum(
	cudaStream_t stream,
	const int *values,
	std::size_t count,
	std::int64_t *sum
);

} // namespace cuda
} // namespace rexlib
