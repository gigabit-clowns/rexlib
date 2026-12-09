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
