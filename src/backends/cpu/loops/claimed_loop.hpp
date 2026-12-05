// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "loop_schedule.hpp"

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
 * @brief Run a claimed loop whose threads each hold a state.
 *
 * A thread makes its state before the first iteration it runs and hands it
 * to every iteration it runs. A thread that claims no iteration makes no
 * state.
 *
 * @tparam MakeState Functor invoked as `make_state()`. It returns the
 * state of a thread.
 * @tparam Body Functor invoked as `body(state, index)` for every index in
 * `[0, count)`, with the state of the thread that runs it.
 * @param schedule The threads to spread the loop over. Its grain is not
 * read: an iteration is always worth a thread.
 * @param count Number of iterations.
 * @param make_state The maker of the states. Invoked concurrently on one
 * and the same object.
 * @param body The loop body. Invoked concurrently on one and the same
 * object.
 *
 * @throws Whatever @p make_state or @p body throws. See
 * @ref thread_pool::run.
 */
template <typename MakeState, typename Body>
void run_claimed_loop(
	const loop_schedule &schedule,
	std::size_t count,
	const MakeState &make_state,
	const Body &body
);

} // namespace cpu
} // namespace rexlib

#include "claimed_loop.inl"
