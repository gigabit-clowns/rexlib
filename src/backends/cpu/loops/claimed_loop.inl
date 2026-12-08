// SPDX-License-Identifier: GPL-3.0-only

#include "claimed_loop.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <atomic>

namespace rexlib
{
namespace cpu
{

template <typename Body>
inline
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	const Body &body
)
{
	if (count == 0)
	{
		return;
	}

	std::atomic<std::size_t> next(0);
	schedule.with_grain(1).run(
		schedule.get_concurrency(),
		[&](std::size_t, std::size_t)
		{
			for (;;)
			{
				const auto index = next.fetch_add(1, std::memory_order_relaxed);
				if (index >= count)
				{
					return;
				}
				body(index);
			}
		}
	);
}

template <typename State, typename Body>
inline
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	span<State> states,
	const Body &body
)
{
	if (count == 0)
	{
		return;
	}
	REXLIB_ASSERT(!states.empty());

	std::atomic<std::size_t> next(0);
	schedule.with_grain(1).run(
		std::min(schedule.get_concurrency(), states.size()),
		[&](std::size_t thread, std::size_t)
		{
			auto &state = states[thread];
			for (;;)
			{
				const auto index = next.fetch_add(1, std::memory_order_relaxed);
				if (index >= count)
				{
					return;
				}
				body(state, index);
			}
		}
	);
}

} // namespace cpu
} // namespace rexlib
