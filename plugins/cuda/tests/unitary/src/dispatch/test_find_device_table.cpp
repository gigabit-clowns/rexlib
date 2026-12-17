// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <dispatch/find_device_table.hpp>

#include "../hardware/test_driver.hpp"

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/typed_program_cache_key.hpp>

#include <cstdint>
#include <memory>
#include <vector>

using namespace rexlib;

namespace
{

std::unique_ptr<const program_cache_key> make_key(int value)
{
	return std::make_unique<typed_program_cache_key<int>>(value);
}

} // anonymous namespace

TEST_CASE(
	"find_device_table should keep a table in the cache and find it there",
	"[find_device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	program_cache cache(4);
	int made = 0;
	const auto make_values = [&made]
	{
		++made;
		return std::vector<float>{ 1.0f, 2.0f, 3.0f };
	};

	const auto first =
		cuda::find_device_table<float>(&cache, make_key(7), 0, make_values);
	const auto second =
		cuda::find_device_table<float>(&cache, make_key(7), 0, make_values);
	const auto other =
		cuda::find_device_table<float>(&cache, make_key(8), 0, make_values);

	CHECK( made == 2 );
	CHECK( first == second );
	CHECK( other != first );
	CHECK( first->get_size() == 3 * sizeof(float) );
}

TEST_CASE(
	"find_device_table should make a table of its own without a cache",
	"[find_device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto make_values = []
	{
		return std::vector<double>{ 1.0 };
	};

	const auto first =
		cuda::find_device_table<double>(nullptr, make_key(1), 0, make_values);
	const auto second =
		cuda::find_device_table<double>(nullptr, make_key(1), 0, make_values);

	CHECK( first != second );
	CHECK( first.use_count() == 1 );
}

TEST_CASE(
	"find_device_table should find a table by its values",
	"[find_device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	program_cache cache(4);
	const std::vector<std::int64_t> values = { 0, 48, 96 };
	const std::vector<std::int64_t> same = values;
	const std::vector<std::int64_t> other = { 0, 48, 104 };

	const auto first = cuda::find_device_table(&cache, 0, make_span(values));
	const auto second = cuda::find_device_table(&cache, 0, make_span(same));
	const auto third = cuda::find_device_table(&cache, 0, make_span(other));

	CHECK( first == second );
	CHECK( third != first );
	CHECK( first->get_size() == 3 * sizeof(std::int64_t) );
}

TEST_CASE(
	"find_device_table should make a table of its own by values without a "
	"cache",
	"[find_device_table]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const std::vector<std::int64_t> values = { 1 };

	const auto first = cuda::find_device_table(nullptr, 0, make_span(values));
	const auto second =
		cuda::find_device_table(nullptr, 0, make_span(values));

	CHECK( first != second );
	CHECK( first.use_count() == 1 );
}
