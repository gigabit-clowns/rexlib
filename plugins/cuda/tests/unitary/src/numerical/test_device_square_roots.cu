// SPDX-License-Identifier: GPL-3.0-only

#include "test_device_square_roots.hpp"

#include <hardware/error.hpp>

#include <rexlib/backends/portable/numerical/floor_square_root.hpp>
#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <cstddef>
#include <memory>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

__global__ void take_square_roots(
	const std::uint64_t *values,
	std::size_t count,
	std::uint64_t *rounded,
	std::uint64_t *floor
)
{
	const auto index = std::size_t(blockIdx.x) * blockDim.x + threadIdx.x;
	if (index < count)
	{
		rounded[index] = portable::rounded_square_root(values[index]);
		floor[index] = portable::floor_square_root(values[index]);
	}
}

/// Frees device memory.
struct device_free
{
	void operator()(std::uint64_t *pointer) const noexcept
	{
		REXLIB_CUDA_CHECK_NO_THROW( cudaFree(pointer) );
	}
};

} // anonymous namespace

device_square_roots compute_device_square_roots(
	const std::vector<std::uint64_t> &values
)
{
	const auto count = values.size();
	const auto bytes = count * sizeof(std::uint64_t);
	REXLIB_CUDA_CHECK( cudaSetDevice(0) );
	std::uint64_t *allocation = nullptr;
	REXLIB_CUDA_CHECK( cudaMalloc(&allocation, 3 * bytes) );
	const std::unique_ptr<std::uint64_t, device_free> owner(allocation);
	std::uint64_t *const buffer = owner.get();

	device_square_roots result{
		std::vector<std::uint64_t>(count),
		std::vector<std::uint64_t>(count)
	};
	REXLIB_CUDA_CHECK(
		cudaMemcpy(buffer, values.data(), bytes, cudaMemcpyHostToDevice)
	);
	const unsigned block = 256;
	const auto grid = static_cast<unsigned>((count + block - 1) / block);
	take_square_roots<<<grid, block>>>(
		buffer,
		count,
		buffer + count,
		buffer + 2 * count
	);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			result.rounded.data(),
			buffer + count,
			bytes,
			cudaMemcpyDeviceToHost
		)
	);
	REXLIB_CUDA_CHECK(
		cudaMemcpy(
			result.floor.data(),
			buffer + 2 * count,
			bytes,
			cudaMemcpyDeviceToHost
		)
	);
	return result;
}

} // namespace cuda
} // namespace rexlib
