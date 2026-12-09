// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "differential_case.hpp"
#include "differential_run.hpp"
#include "placement_assignment.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Check that two contexts agree on a case wherever its operands lie.
 *
 * Each assignment is one run and one `CHECK`, whose message names the case,
 * the assignment, the seed and what went wrong.
 *
 * @param runner What runs the case on both contexts.
 * @param test The case.
 * @param assignments Where its operands lie, run by run.
 * @param seed The seed of the first run; each next run takes the next one.
 * @return std::size_t The number of runs whose outputs were compared.
 */
std::size_t check_agreement(
	const differential_run &runner,
	const differential_case &test,
	span<const placement_assignment> assignments,
	std::uint64_t seed
);

} // namespace cuda
} // namespace rexlib
