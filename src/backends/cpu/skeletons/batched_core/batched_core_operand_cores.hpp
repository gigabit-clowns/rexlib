// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <cstddef>

namespace rexlib
{

class batched_core_layout_plan;

namespace cpu
{

/**
 * @brief Get the core of an output of a batched_core_layout_plan.
 *
 * @param plan The plan.
 * @param output The index of the output. Its core has at most three axes.
 * @return operand_core Its core.
 */
operand_core get_output_core(
	const batched_core_layout_plan &plan,
	std::size_t output
) noexcept;

/**
 * @brief Get the core of an input of a batched_core_layout_plan.
 *
 * @param plan The plan.
 * @param input The index of the input. Its core has at most three axes.
 * @return operand_core Its core.
 */
operand_core get_input_core(
	const batched_core_layout_plan &plan,
	std::size_t input
) noexcept;

} // namespace cpu
} // namespace rexlib
