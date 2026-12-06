// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "loop_schedule.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run a loop whose iterations are claimed one at a time by the
 * threads of a schedule.
 *
 * Every thread of the schedule takes the next unclaimed iteration until
 * none is left, so iterations of uneven cost balance out. Which thread runs
 * an iteration depends on timing; the set of iterations run does not.
 *
 * @tparam Body Functor invoked as `body(index)` for every index in
 * `[0, count)`.
 * @param schedule The threads to spread the loop over. Its grain is not
 * read: an iteration is always worth a thread.
 * @param count Number of iterations.
 * @param body The loop body. Invoked concurrently on one and the same
 * object.
 *
 * @throws Whatever @p body throws. See @ref thread_pool::run.
 */
template <typename Body>
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	const Body &body
);

/**
 * @brief Run a claimed loop whose threads each use a state.
 *
 * A thread that runs the loop takes one of the states and hands it to
 * every iteration it runs. No two threads take the same state, so the loop
 * runs on as many threads as there are states at most.
 *
 * @tparam State The type of a state.
 * @tparam Body Functor invoked as `body(state, index)` for every index in
 * `[0, count)`, with the state of the thread that runs it.
 * @param schedule The threads to spread the loop over. Its grain is not
 * read: an iteration is always worth a thread.
 * @param count Number of iterations.
 * @param states The states. Not empty unless @p count is 0.
 * @param body The loop body. Invoked concurrently on one and the same
 * object.
 *
 * @throws Whatever @p body throws. See @ref thread_pool::run.
 */
template <typename State, typename Body>
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	span<State> states,
	const Body &body
);

} // namespace cpu
} // namespace rexlib

#include "claimed_loop.inl"
