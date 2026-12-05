// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/claimed_loop.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/span.hpp>

#include <array>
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
	const loop_schedule schedule(pool, 1);
	const std::size_t iteration_count = 1000;
	// A state counts the iterations it is handed and those running with it
	// at the moment.
	std::vector<std::array<std::atomic<int>, 2>> states(
		schedule.get_concurrency()
	);
	std::atomic<int> shared_states(0);
	std::vector<std::unique_ptr<std::atomic<int>>> visits;
	for (std::size_t i = 0; i < iteration_count; ++i)
	{
		visits.push_back(std::make_unique<std::atomic<int>>(0));
	}

	run_claimed_loop(
		schedule,
		iteration_count,
		rexlib::make_span(states),
		[&](std::array<std::atomic<int>, 2> &state, std::size_t index)
		{
			if (state[1].fetch_add(1) != 0)
			{
				shared_states.fetch_add(1);
			}
			state[0].fetch_add(1);
			visits[index]->fetch_add(1);
			state[1].fetch_sub(1);
		}
	);

	for (const auto &visit : visits)
	{
		CHECK( visit->load() == 1 );
	}
	int handed = 0;
	for (const auto &state : states)
	{
		handed += state[0].load();
	}
	CHECK( handed == static_cast<int>(iteration_count) );
	CHECK( shared_states.load() == 0 );
}

TEST_CASE(
	"run_claimed_loop should touch no state for a count of 0",
	"[claimed_loop]"
)
{
	thread_pool pool(2);
	const loop_schedule schedule(pool, 1);
	std::vector<int> states(schedule.get_concurrency(), 7);

	run_claimed_loop(
		schedule,
		0,
		rexlib::make_span(states),
		[](int &state, std::size_t) { state = 0; }
	);

	CHECK( states == std::vector<int>(states.size(), 7) );
}

TEST_CASE(
	"run_claimed_loop should keep the state of a thread from one iteration "
	"to the next",
	"[claimed_loop]"
)
{
	std::vector<std::size_t> states = { 10, 99 };
	std::vector<std::size_t> seen;

	run_claimed_loop(
		loop_schedule(),
		4,
		rexlib::make_span(states),
		[&](std::size_t &state, std::size_t index)
		{
			state += index;
			seen.push_back(state);
		}
	);

	CHECK( seen == std::vector<std::size_t>{ 10, 11, 13, 16 } );
	CHECK( states == std::vector<std::size_t>{ 16, 99 } );
}

TEST_CASE(
	"run_claimed_loop should run on no more threads than it has states",
	"[claimed_loop]"
)
{
	thread_pool pool(4);
	const loop_schedule schedule(pool, 1);
	const std::size_t iteration_count = 500;
	// A state counts the iterations it is handed and those running with it
	// at the moment.
	std::vector<std::array<std::atomic<int>, 2>> states(2);
	std::atomic<int> shared_states(0);

	run_claimed_loop(
		schedule,
		iteration_count,
		rexlib::make_span(states),
		[&](std::array<std::atomic<int>, 2> &state, std::size_t)
		{
			if (state[1].fetch_add(1) != 0)
			{
				shared_states.fetch_add(1);
			}
			state[0].fetch_add(1);
			state[1].fetch_sub(1);
		}
	);

	CHECK(
		states[0][0].load() + states[1][0].load() ==
		static_cast<int>(iteration_count)
	);
	CHECK( shared_states.load() == 0 );
}
