// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_launcher.hpp"
#include "reduction_plan.hpp"

#include <array>
#include <cstddef>

namespace rexlib
{
namespace cuda
{

class launch_context;

/**
 * @brief Run the passes of a reduction.
 *
 * For each launch of the kept layout the passes run one after the other, so
 * the scratch of one is free for the next. The first runs once for each
 * launch of the reduced layout, each after the first merging into the
 * accumulators of the one before.
 *
 * @tparam Inputs Number of inputs.
 * @tparam Counters Number of counters of the reduced layout, after the
 * inputs.
 * @param plan The plan of the reduction.
 * @param launcher The launcher, for the element types of the operands,
 * with a launch function.
 * @param output The start of the buffer of the output, reachable from the
 * device.
 * @param inputs The start of the buffer of each input, reachable from the
 * device.
 * @param scratch Room for the accumulators the first pass leaves, one per
 * kept element and chunk, of the launcher's size and alignment; null when
 * the plan leaves none.
 * @param context The context the passes are launched in.
 *
 * @throws error If a launch fails.
 */
template <std::size_t Inputs, std::size_t Counters>
void run_reduction_passes(
	const reduction_plan &plan,
	const reduction_launcher<Inputs, Counters> &launcher,
	void *output,
	const std::array<const void*, Inputs> &inputs,
	void *scratch,
	const launch_context &context
);

} // namespace cuda
} // namespace rexlib

#include "reduction_passes.inl"
