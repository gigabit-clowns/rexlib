// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E2. Half conversion on the device against the CPU's, bit for
// bit: every half to float, and every float to half.

#include "../cuda/element_model.hpp"
#include "device_run.hpp"

#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <core/numerical/float16_conversions.hpp>

#include <cstdint>
#include <thread>

namespace
{

using rexlib::cuda::half_bits;

__global__ void widen_kernel(std::uint32_t count, float *result)
{
	const std::uint32_t i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i < count)
	{
		result[i] = rexlib::cuda::half_to_float(
			half_bits{ static_cast<unsigned short>(i) }
		);
	}
}

__global__ void narrow_kernel(
	std::uint32_t first, std::uint32_t count, half_bits *result
)
{
	const std::uint32_t i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i < count)
	{
		const std::uint32_t bits = first + i;
		float value;
		memcpy(&value, &bits, sizeof(value));
		result[i] = rexlib::cuda::float_to_half(value);
	}
}

std::uint16_t cpu_narrow(std::uint32_t bits)
{
	float value;
	std::memcpy(&value, &bits, sizeof(value));
	const rexlib::float16_t half = rexlib::float_to_float16(value);
	std::uint16_t result;
	std::memcpy(&result, &half, sizeof(result));
	return result;
}

float cpu_widen(std::uint16_t bits)
{
	rexlib::float16_t half;
	std::memcpy(static_cast<void*>(&half), &bits, sizeof(bits));
	return rexlib::float16_to_float(half);
}

bool is_nan_bits(std::uint32_t bits)
{
	return (bits & 0x7F800000U) == 0x7F800000U && (bits & 0x007FFFFFU) != 0;
}

} // namespace

int main(int argc, char **argv)
{
	const bool plant = argc > 1 && std::strcmp(argv[1], "--plant") == 0;

	// Half to float, all 65,536.
	{
		const std::uint32_t count = 1U << 16;
		const spike::device_array<float> device_result(count);
		widen_kernel<<<count / 256, 256>>>(count, device_result.get());
		SPIKE_CHECK(cudaGetLastError());
		SPIKE_CHECK(cudaDeviceSynchronize());
		auto device = device_result.download();
		if (plant)
		{
			device[12345] = 0.0F;
		}
		std::size_t different = 0;
		std::size_t nan_different = 0;
		for (std::uint32_t i = 0; i < count; ++i)
		{
			const float reference = cpu_widen(static_cast<std::uint16_t>(i));
			if (std::memcmp(&reference, &device[i], sizeof(float)) != 0)
			{
				if (reference != reference && device[i] != device[i])
				{
					++nan_different;
				}
				else
				{
					if (different < 5)
					{
						std::uint32_t a;
						std::uint32_t b;
						std::memcpy(&a, &reference, 4);
						std::memcpy(&b, &device[i], 4);
						std::printf(
							"  half %04x: CPU %08x device %08x\n", i, a, b
						);
					}
					++different;
				}
			}
		}
		std::printf(
			"half to float: %zu of %u differ; %zu more only in the bits of "
			"a NaN\n", different, count, nan_different
		);
	}

	// Float to half, all 2^32, in chunks, the CPU side on threads.
	{
		const std::uint32_t chunk = 1U << 24;
		const unsigned thread_count = 6;
		const spike::device_array<half_bits> device_result(chunk);
		std::uint64_t different = 0;
		std::uint64_t nan_different = 0;
		std::uint32_t examples = 0;
		for (std::uint64_t first = 0; first < (1ULL << 32); first += chunk)
		{
			narrow_kernel<<<chunk / 256, 256>>>(
				static_cast<std::uint32_t>(first), chunk, device_result.get()
			);
			SPIKE_CHECK(cudaGetLastError());
			const auto device = device_result.download();

			std::vector<std::uint64_t> counts(thread_count, 0);
			std::vector<std::uint64_t> nan_counts(thread_count, 0);
			std::vector<std::uint32_t> firsts(thread_count, 0xFFFFFFFFU);
			std::vector<std::thread> threads;
			for (unsigned t = 0; t < thread_count; ++t)
			{
				threads.emplace_back([&, t]()
				{
					for (std::uint32_t i = t; i < chunk; i += thread_count)
					{
						const auto bits = static_cast<std::uint32_t>(first + i);
						const std::uint16_t reference = cpu_narrow(bits);
						if (reference != device[i].bits)
						{
							if (is_nan_bits(bits))
							{
								++nan_counts[t];
							}
							else
							{
								if (counts[t] == 0)
								{
									firsts[t] = i;
								}
								++counts[t];
							}
						}
					}
				});
			}
			for (auto &thread : threads)
			{
				thread.join();
			}
			for (unsigned t = 0; t < thread_count; ++t)
			{
				different += counts[t];
				nan_different += nan_counts[t];
				if (counts[t] != 0 && examples < 8)
				{
					const auto bits =
						static_cast<std::uint32_t>(first + firsts[t]);
					std::printf(
						"  float %08x: CPU %04x device %04x\n", bits,
						cpu_narrow(bits), device[firsts[t]].bits
					);
					++examples;
				}
			}
		}
		std::printf(
			"float to half: %llu of 2^32 differ; %llu more only for a NaN "
			"input\n",
			static_cast<unsigned long long>(different),
			static_cast<unsigned long long>(nan_different)
		);
	}
	return 0;
}
