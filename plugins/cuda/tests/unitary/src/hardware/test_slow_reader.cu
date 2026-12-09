// SPDX-License-Identifier: GPL-3.0-only

#include "test_slow_reader.hpp"

#include <hardware/error.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Cycles each value is waited on before it is read.
constexpr long long cycles_per_value = 2000000;

__global__ void slow_sum(
	const int *values,
	std::size_t count,
	std::int64_t *sum
)
{
	std::int64_t result = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto start = clock64();
		while (clock64() - start < cycles_per_value)
		{
		}
		result += values[i];
	}

	*sum = result;
}

} // anonymous namespace

void issue_slow_sum(
	cudaStream_t stream,
	const int *values,
	std::size_t count,
	std::int64_t *sum
)
{
	slow_sum<<<1, 1, 0, stream>>>(values, count, sum);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
