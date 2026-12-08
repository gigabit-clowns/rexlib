// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/parallel_grain.hpp>

#include <algorithm>
#include <cstddef>

using namespace rexlib::cpu;

TEST_CASE(
	"grain_for_cost should divide the grain by the cost of an iteration",
	"[parallel_grain]"
)
{
	const auto grain = get_parallel_grain_size();

	CHECK( grain > 0 );
	CHECK( grain_for_cost(0) == grain );
	CHECK( grain_for_cost(1) == grain );
	CHECK( grain_for_cost(2) == (grain / 2 > 0 ? grain / 2 : 1) );
	CHECK( grain_for_cost(grain * 4) == 1 );
}

TEST_CASE(
	"should_split_inner_space should prefer the outer space while it has "
	"the parallelism to spare",
	"[parallel_grain]"
)
{
	const auto inner = std::max<std::size_t>(get_parallel_grain_size(), 8);

	CHECK_FALSE( should_split_inner_space(8, inner, 4) );
	CHECK_FALSE( should_split_inner_space(100, inner, 4) );
}

TEST_CASE(
	"should_split_inner_space should split the inner space of too few "
	"outer iterations",
	"[parallel_grain]"
)
{
	const auto inner = std::max<std::size_t>(get_parallel_grain_size(), 8);

	CHECK( should_split_inner_space(1, inner, 4) );
	CHECK( should_split_inner_space(7, inner, 4) );
}

TEST_CASE(
	"should_split_inner_space should split nothing without workers, "
	"iterations or a grain of work",
	"[parallel_grain]"
)
{
	const auto grain = get_parallel_grain_size();
	const auto inner = std::max<std::size_t>(grain, 8);

	CHECK_FALSE( should_split_inner_space(1, inner, 1) );
	CHECK_FALSE( should_split_inner_space(0, inner, 4) );
	CHECK_FALSE( should_split_inner_space(1, 7, 4) );
	if (grain > 8)
	{
		CHECK_FALSE( should_split_inner_space(1, grain - 1, 4) );
	}
}

TEST_CASE(
	"count_inner_chunks should cut no chunk of less than a grain",
	"[parallel_grain]"
)
{
	const auto grain = get_parallel_grain_size();

	CHECK( count_inner_chunks(1, 2*grain - 1, 8) == 1 );
	CHECK( count_inner_chunks(1, 3*grain, 8) == 3 );
	CHECK( count_inner_chunks(3, grain, 8) == 3 );
}

TEST_CASE(
	"count_inner_chunks should cut at most one chunk per thread and per "
	"inner iteration",
	"[parallel_grain]"
)
{
	const auto grain = get_parallel_grain_size();

	CHECK( count_inner_chunks(1, 100*grain, 8) == 8 );
	CHECK( count_inner_chunks(100*grain, 2, 8) == 2 );
}

TEST_CASE(
	"count_inner_chunks should cut one chunk when there is nothing to cut",
	"[parallel_grain]"
)
{
	CHECK( count_inner_chunks(0, 0, 8) == 1 );
	CHECK( count_inner_chunks(1, 1, 8) == 1 );
}

TEST_CASE(
	"should_split_inner_space should measure the work by the cost of the "
	"outer iterations when it is given one",
	"[parallel_grain]"
)
{
	const auto grain = get_parallel_grain_size();

	CHECK( should_split_inner_space(1, 8, 4, grain) );
	CHECK( should_split_inner_space(7, 8, 4, grain) );
	CHECK_FALSE( should_split_inner_space(1, 7, 4, grain) );
	CHECK_FALSE( should_split_inner_space(8, 8, 4, grain) );
	CHECK_FALSE( should_split_inner_space(1, grain + 8, 4, 0) );
	if (grain > 1)
	{
		CHECK_FALSE( should_split_inner_space(1, grain + 8, 4, grain - 1) );
	}
}
