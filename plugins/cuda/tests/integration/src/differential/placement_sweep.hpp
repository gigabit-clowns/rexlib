// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "differential_case.hpp"
#include "operand_placement.hpp"
#include "placement_assignment.hpp"

#include <rexlib/core/span.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Place every operand of a case alike.
 *
 * An operand the placement's layout does not apply to, and an output when
 * the layout is a broadcast, is contiguous in the same memory.
 *
 * @param test The case.
 * @param placement The placement.
 * @return placement_assignment The assignment.
 */
placement_assignment make_uniform_assignment(
	const differential_case &test,
	const operand_placement &placement
);

/**
 * @brief Place the inputs of a case contiguous in device memory and leave
 * its outputs for the library to allocate.
 *
 * @param test The case, whose outputs are deduced.
 * @return placement_assignment The assignment.
 * @throws std::invalid_argument If the outputs of @p test were given.
 */
placement_assignment make_allocated_assignment(const differential_case &test);

/**
 * @brief Make the assignments of a case that place outputs on inputs.
 *
 * The inputs lie as @ref make_uniform_assignment places them. An output is
 * on an input of its type and extents that is not broadcast and that no
 * other output is on, or lies as the uniform assignment places it. The
 * assignments are every such choice with an output on an input: outputs
 * vary from the last to the first, each over the inputs in order and then
 * over its own placement.
 *
 * @param test The case.
 * @param placement The placement of the operands it applies to.
 * @return std::vector<placement_assignment> The assignments, none if no
 * output can be on an input.
 */
std::vector<placement_assignment> make_in_place_assignments(
	const differential_case &test,
	const operand_placement &placement
);

/**
 * @brief Make the assignments that sweep the layouts of a case.
 *
 * They are, in order: the outputs allocated by the library, if they are
 * deduced; every operand contiguous in device memory; then, for each
 * memory, each operand in turn in each layout that applies to it, the
 * others contiguous in device memory; then, for each memory, each layout
 * on every operand it applies to, when it applies to two or more.
 *
 * @param test The case.
 * @param memories The memories to sweep.
 * @return std::vector<placement_assignment> The assignments.
 */
std::vector<placement_assignment> make_layout_sweep(
	const differential_case &test,
	span<const operand_placement::memory> memories
);

} // namespace cuda
} // namespace rexlib
