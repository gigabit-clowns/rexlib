// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E0. One trivial kernel, to be built for several architecture
// lists and launched on this GPU: does the driver run what the toolkit
// produced, and what does the first launch cost.

#include "device_run.hpp"

#include <chrono>

__global__ void fill_kernel(unsigned count, int *result)
{
	const unsigned i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i < count)
	{
		result[i] = static_cast<int>(i) * 3 + 1;
	}
}

int main()
{
	using clock = std::chrono::steady_clock;
	const auto start = clock::now();
	const unsigned count = 1U << 16;
	const spike::device_array<int> device_result(count);
	const auto ready = clock::now();
	fill_kernel<<<count / 256, 256>>>(count, device_result.get());
	const cudaError_t launched = cudaGetLastError();
	const cudaError_t finished = cudaDeviceSynchronize();
	const auto done = clock::now();
	if (launched != cudaSuccess || finished != cudaSuccess)
	{
		std::printf(
			"FAILED: launch: %s; synchronize: %s\n",
			cudaGetErrorString(launched), cudaGetErrorString(finished)
		);
		return 1;
	}
	const auto values = device_result.download();
	const bool correct = values[0] == 1 && values[count - 1] ==
		static_cast<int>(count - 1) * 3 + 1;
	const auto ms = [](clock::duration d)
	{
		return std::chrono::duration<double, std::milli>(d).count();
	};
	std::printf(
		"%s; context %.0f ms, first launch %.1f ms\n",
		correct ? "runs" : "WRONG RESULT", ms(ready - start), ms(done - ready)
	);
	return correct ? 0 : 1;
}
