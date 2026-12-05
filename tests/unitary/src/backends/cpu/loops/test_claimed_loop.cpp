// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/claimed_loop.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>

#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib::cpu;

TEST_CASE(
	"run_claimed_loop should run every iteration exactly once",
	"[claimed_loop]"
)
{
	thread_pool pool(3);
	const std::size_t count = 1000;
	std::vector<std::unique_ptr<std::atomic<int>>> visits;
	for (std::size_t i = 0; i < count; ++i)
	{
		visits.push_back(std::make_unique<std::atomic<int>>(0));
	}

	run_claimed_loop(
		loop_schedule(pool, 1),
		count,
		[&](std::size_t index)
		{
			visits[index]->fetch_add(1);
		}
	);

	for (const auto &visit : visits)
	{
		CHECK( visit->load() == 1 );
	}
}

TEST_CASE(
	"run_claimed_loop should run nothing for a count of 0",
	"[claimed_loop]"
)
{
	thread_pool pool(0);
	std::size_t calls = 0;

	run_claimed_loop(loop_schedule(pool, 1), 0, [&](std::size_t) { ++calls; });

	CHECK( calls == 0 );
}

TEST_CASE(
	"run_claimed_loop should rethrow what an iteration throws",
	"[claimed_loop]"
)
{
	thread_pool pool(2);

	CHECK_THROWS_AS(
		run_claimed_loop(
			loop_schedule(pool, 1),
			8,
			[](std::size_t index)
			{
				if (index == 5)
				{
					throw std::runtime_error("five");
				}
			}
		),
		std::runtime_error
	);
}

TEST_CASE(
	"run_claimed_loop should run every iteration for a schedule without a "
	"pool",
	"[claimed_loop]"
)
{
	std::vector<int> visits(16, 0);

	run_claimed_loop(
		loop_schedule(),
		visits.size(),
		[&](std::size_t index)
		{
			++visits[index];
		}
	);

	CHECK( visits == std::vector<int>(16, 1) );
}

TEST_CASE(
	"run_claimed_loop should hand every iteration the state of the thread "
	"that runs it, and run each exactly once",
	"[claimed_loop]"
)
{
	thread_pool pool(3);
	const std::size_t iteration_count = 1000;
	std::atomic<int> states(0);
	std::atomic<std::size_t> total(0);
	std::vector<std::unique_ptr<std::atomic<int>>> visits;
	for (std::size_t i = 0; i < iteration_count; ++i)
	{
		visits.push_back(std::make_unique<std::atomic<int>>(0));
	}

	run_claimed_loop(
		loop_schedule(pool, 1),
		iteration_count,
		[&]
		{
			states.fetch_add(1);
			return std::vector<std::size_t>();
		},
		[&](std::vector<std::size_t> &claimed, std::size_t index)
		{
			// A state shared by two threads would lose or repeat entries.
			claimed.push_back(index);
			visits[index]->fetch_add(1);
			total.fetch_add(claimed.size() == 1 ? 1 : 0);
		}
	);

	for (const auto &visit : visits)
	{
		CHECK( visit->load() == 1 );
	}
	CHECK( states.load() >= 1 );
	CHECK( states.load() <= 4 );
	CHECK( total.load() == static_cast<std::size_t>(states.load()) );
}

TEST_CASE(
	"run_claimed_loop should make no state for a count of 0",
	"[claimed_loop]"
)
{
	thread_pool pool(2);
	std::atomic<int> states(0);

	run_claimed_loop(
		loop_schedule(pool, 1),
		0,
		[&]
		{
			states.fetch_add(1);
			return 0;
		},
		[](int, std::size_t) {}
	);

	CHECK( states.load() == 0 );
}

TEST_CASE(
	"run_claimed_loop should keep the state of a thread from one iteration "
	"to the next",
	"[claimed_loop]"
)
{
	std::vector<std::size_t> seen;

	run_claimed_loop(
		loop_schedule(),
		4,
		[] { return std::size_t(10); },
		[&](std::size_t &state, std::size_t index)
		{
			state += index;
			seen.push_back(state);
		}
	);

	CHECK( seen == std::vector<std::size_t>{ 10, 11, 13, 16 } );
}
