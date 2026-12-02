// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib::cpu;

TEST_CASE(
	"loop_schedule should run on the calling thread when default constructed",
	"[loop_schedule]"
)
{
	const loop_schedule schedule;

	CHECK( schedule.get_concurrency() == 1 );
	CHECK( schedule.get_grain_size() == 1 );

	// The whole range reaches the body in one call.
	std::vector<std::size_t> bounds;
	schedule.run(
		7,
		[&bounds] (std::size_t begin, std::size_t end)
		{
			bounds.push_back(begin);
			bounds.push_back(end);
		}
	);
	CHECK( bounds == std::vector<std::size_t>{ 0, 7 } );
}

TEST_CASE(
	"loop_schedule should not call the body of an empty loop",
	"[loop_schedule]"
)
{
	thread_pool pool(2);
	const auto schedule =
		GENERATE(0, 1) == 0 ? loop_schedule() : loop_schedule(pool, 1);

	bool called = false;
	schedule.run(0, [&called] (std::size_t, std::size_t) { called = true; });

	CHECK_FALSE( called );
}

TEST_CASE(
	"loop_schedule should spread a loop over the threads of its pool",
	"[loop_schedule]"
)
{
	thread_pool pool(3);
	const loop_schedule schedule(pool, 4);

	CHECK( schedule.get_concurrency() == pool.get_size() );
	CHECK( schedule.get_grain_size() == 4 );

	// Every element is visited exactly once, each by the range holding it.
	std::vector<int> visits(100, 0);
	schedule.run(
		visits.size(),
		[&visits] (std::size_t begin, std::size_t end)
		{
			for (std::size_t i = begin; i < end; ++i)
			{
				++visits[i];
			}
		}
	);
	CHECK( visits == std::vector<int>(100, 1) );
}

TEST_CASE(
	"loop_schedule should change its grain and keep its threads",
	"[loop_schedule]"
)
{
	thread_pool pool(3);
	const loop_schedule schedule(pool, 4);

	const auto coarse = schedule.with_grain(64);

	CHECK( coarse.get_grain_size() == 64 );
	CHECK( coarse.get_concurrency() == schedule.get_concurrency() );
	CHECK( schedule.get_grain_size() == 4 );
}

TEST_CASE(
	"loop_schedule should drop its threads and keep its grain when made "
	"serial",
	"[loop_schedule]"
)
{
	thread_pool pool(3);
	const loop_schedule schedule(pool, 4);

	const auto serial = schedule.serial();

	CHECK( serial.get_concurrency() == 1 );
	CHECK( serial.get_grain_size() == 4 );
}
