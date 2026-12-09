// SPDX-License-Identifier: GPL-3.0-only

#include "planted.hpp"

#include "../hardware/error.hpp"

namespace rexlib
{
namespace cuda
{
namespace spike
{

namespace
{

__global__ void overflowing_kernel(std::size_t count, int *result)
{
	const std::size_t i =
		blockIdx.x * static_cast<std::size_t>(blockDim.x) + threadIdx.x;
	if (i < count)
	{
		result[i + 10] = static_cast<int>(i);
	}
}

} // namespace

int planted_host_overflow(std::size_t count)
{
	volatile int *values = new int[count];
	values[count] = 7;
	const int result = values[count];
	delete[] values;
	return result;
}

void planted_device_overflow(
	cudaStream_t stream,
	std::size_t count,
	int *result
)
{
	overflowing_kernel<<<1, 256, 0, stream>>>(count, result);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace spike
} // namespace cuda
} // namespace rexlib
