// SPDX-License-Identifier: GPL-3.0-only

// A0 spike, E3. Philox, key derivation and the normal deviate on the device
// against the CPU backend's own code.

#include "../cuda/portable_configuration.hpp"
#include "../portable/philox.hpp"
#include "device_run.hpp"

#include <random/philox.hpp>
#include <random/random_key.hpp>
#include <random/standard_normal.hpp>

namespace
{

struct words
{
	std::uint32_t values[4];
};

std::uint64_t key_of(std::uint32_t i)
{
	return 0x9E3779B97F4A7C15ULL * (i / 4096 + 1);
}

REXLIB_PORTABLE_FUNCTION std::uint64_t block_of(std::uint32_t i)
{
	// Small counters, and counters that use the high word.
	return (i % 2 == 0) ? i : (static_cast<std::uint64_t>(i) << 31) + i;
}

REXLIB_KERNEL_ENTRY void philox_kernel(
	std::uint32_t count, std::uint64_t key_step, words *blocks,
	std::uint64_t *keys, double *deviates
)
{
	const std::uint32_t i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i < count)
	{
		using namespace rexlib::portable;
		const std::uint64_t key = key_step * (i / 4096 + 1);
		const auto block = philox4x32_10(
			make_philox_counter(block_of(i), 0, philox_domain::draw),
			make_philox_key(key)
		);
		blocks[i] = words{{ block[0], block[1], block[2], block[3] }};
		keys[i] = derive_key(key, block_of(i));
		deviates[i] = standard_normal(key, block_of(i));
	}
}

std::int64_t ordered(double value)
{
	std::int64_t bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return bits < 0 ? -(bits & 0x7FFFFFFFFFFFFFFFLL) : bits;
}

} // namespace

int main(int argc, char **argv)
{
	const bool plant = argc > 1 && std::strcmp(argv[1], "--plant") == 0;
	const std::uint32_t count = 1U << 22;
	const spike::device_array<words> device_blocks(count);
	const spike::device_array<std::uint64_t> device_keys(count);
	const spike::device_array<double> device_deviates(count);
	philox_kernel<<<count / 256, 256>>>(
		count, 0x9E3779B97F4A7C15ULL, device_blocks.get(), device_keys.get(),
		device_deviates.get()
	);
	SPIKE_CHECK(cudaGetLastError());
	auto blocks = device_blocks.download();
	const auto keys = device_keys.download();
	const auto deviates = device_deviates.download();
	if (plant)
	{
		blocks[1000].values[2] ^= 1U;
	}

	std::size_t block_differences = 0;
	std::size_t key_differences = 0;
	std::size_t deviate_differences = 0;
	std::int64_t max_ulp = 0;
	for (std::uint32_t i = 0; i < count; ++i)
	{
		using namespace rexlib::cpu;
		const auto reference = philox4x32_10(
			make_philox_counter(block_of(i), 0, philox_domain::draw),
			make_philox_key(key_of(i))
		);
		block_differences += std::memcmp(
			reference.data(), blocks[i].values, sizeof(words)
		) != 0;
		key_differences += derive_key(key_of(i), block_of(i)) != keys[i];
		const double deviate = standard_normal(key_of(i), block_of(i));
		const std::int64_t distance = ordered(deviate) - ordered(deviates[i]);
		deviate_differences += distance != 0;
		max_ulp = std::max(max_ulp, distance < 0 ? -distance : distance);
	}
	std::printf("philox blocks: %zu of %u differ\n", block_differences, count);
	std::printf("derived keys: %zu of %u differ\n", key_differences, count);
	std::printf(
		"standard normal: %zu of %u differ, at most %lld ulp\n",
		deviate_differences, count, static_cast<long long>(max_ulp)
	);
	return (block_differences == 0 && key_differences == 0) ? 0 : 1;
}
