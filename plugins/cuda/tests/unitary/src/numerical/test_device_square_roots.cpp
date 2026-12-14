// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "test_device_square_roots.hpp"

#include "../hardware/test_driver.hpp"

#include <rexlib/backends/portable/numerical/floor_square_root.hpp>
#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace rexlib;

namespace
{

/// The integers around every change of either root up to 2^17, on both
/// sides of 2^32, where the estimate changes precision, and up to 2^62.
std::vector<std::uint64_t> list_boundaries()
{
	std::vector<std::uint64_t> result;
	const auto add_around = [&result] (std::uint64_t value)
	{
		result.push_back(value - 1);
		result.push_back(value);
		result.push_back(value + 1);
	};
	for (std::uint64_t root = 1; root <= (std::uint64_t(1) << 17); ++root)
	{
		add_around(root * root);
		add_around(root * (root + 1));
	}
	for (std::uint64_t root = (std::uint64_t(1) << 31) - 64;
		root < (std::uint64_t(1) << 31);
		++root)
	{
		add_around(root * root);
		add_around(root * (root + 1));
	}
	add_around(std::uint64_t(1) << 32);
	result.push_back(std::uint64_t(1) << 62);
	result.push_back(0);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"rounded_square_root and floor_square_root should give the same roots "
	"on the device as on the host",
	"[square_root][device]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto values = list_boundaries();
	const auto roots = cuda::compute_device_square_roots(values);

	std::size_t mismatches = 0;
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		mismatches += roots.rounded[i] !=
			portable::rounded_square_root(values[i]) ? 1 : 0;
		mismatches += roots.floor[i] !=
			portable::floor_square_root(values[i]) ? 1 : 0;
	}
	CHECK( mismatches == 0 );
}
