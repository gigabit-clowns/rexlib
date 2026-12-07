// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E1. REXLIB_ASSERT inside a portable function that a kernel
// calls: what a failing assertion does on the device.

#include "../cuda/portable_configuration.hpp"
#include "../portable/portable.hpp"
#include "device_run.hpp"

#include <rexlib/core/platform/assert.hpp>

REXLIB_PORTABLE_FUNCTION inline int checked_load(const int *ptr, int limit)
{
	REXLIB_ASSERT(*ptr < limit);
	return *ptr;
}

REXLIB_KERNEL_ENTRY void kernel(unsigned count, int limit, int *values)
{
	const unsigned i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i < count)
	{
		values[i] = checked_load(values + i, limit) + 1;
	}
}

int main()
{
	std::vector<int> values(256);
	for (int i = 0; i < 256; ++i)
	{
		values[i] = i;
	}
	for (const int limit : { 1000, 100 })
	{
		const spike::device_array<int> device(values);
		kernel<<<1, 256>>>(256, limit, device.get());
		const cudaError_t launched = cudaGetLastError();
		const cudaError_t finished = cudaDeviceSynchronize();
		std::printf(
			"limit %d: launch: %s; synchronize: %s\n", limit,
			cudaGetErrorString(launched), cudaGetErrorString(finished)
		);
		if (finished != cudaSuccess)
		{
			const cudaError_t after = cudaDeviceSynchronize();
			std::printf("  a later call: %s\n", cudaGetErrorString(after));
			return 0;
		}
	}
	return 0;
}
