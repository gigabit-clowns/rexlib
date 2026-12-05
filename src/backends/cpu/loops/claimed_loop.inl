// SPDX-License-Identifier: GPL-3.0-only

#include "claimed_loop.hpp"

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

template <typename MakeState, typename Body>
inline
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	const MakeState &make_state,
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
			auto index = next.fetch_add(1, std::memory_order_relaxed);
			if (index >= count)
			{
				return;
			}

			auto state = make_state();
			while (index < count)
			{
				body(state, index);
				index = next.fetch_add(1, std::memory_order_relaxed);
			}
		}
	);
}

} // namespace cpu
} // namespace rexlib
