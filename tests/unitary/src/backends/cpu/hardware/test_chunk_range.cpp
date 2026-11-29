// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/hardware/chunk_range.hpp>

#include <cstddef>

using namespace rexlib::cpu;

TEST_CASE(
	"compute_chunk_range should cut a range into equal chunks when the "
	"count is a multiple of the chunk count",
	"[chunk_range]"
)
{
	std::size_t begin = 0;
	std::size_t end = 0;

	compute_chunk_range(12, 3, 0, begin, end);
	CHECK( begin == 0 );
	CHECK( end == 4 );

	compute_chunk_range(12, 3, 2, begin, end);
	CHECK( begin == 8 );
	CHECK( end == 12 );
}

TEST_CASE(
	"compute_chunk_range should make the first chunks one iteration longer "
	"when the count is not a multiple of the chunk count",
	"[chunk_range]"
)
{
	std::size_t begin = 0;
	std::size_t end = 0;

	compute_chunk_range(11, 4, 0, begin, end);
	CHECK( begin == 0 );
	CHECK( end == 3 );

	compute_chunk_range(11, 4, 2, begin, end);
	CHECK( begin == 6 );
	CHECK( end == 9 );

	compute_chunk_range(11, 4, 3, begin, end);
	CHECK( begin == 9 );
	CHECK( end == 11 );
}

TEST_CASE(
	"compute_chunk_range should cover the range with consecutive chunks",
	"[chunk_range]"
)
{
	const std::size_t count = 23;
	const std::size_t chunk_count = 5;
	std::size_t expected_begin = 0;

	for (std::size_t chunk = 0; chunk < chunk_count; ++chunk)
	{
		std::size_t begin = 0;
		std::size_t end = 0;
		compute_chunk_range(count, chunk_count, chunk, begin, end);

		CHECK( begin == expected_begin );
		CHECK( end > begin );
		expected_begin = end;
	}

	CHECK( expected_begin == count );
}
