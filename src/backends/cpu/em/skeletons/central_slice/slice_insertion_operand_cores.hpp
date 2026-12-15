// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <core/layout/operand_core.hpp>

#include <cstddef>

namespace rexlib
{

class slice_insertion_layout_plan;

namespace cpu
{

/**
 * @brief Get the core of an output of a slice_insertion_layout_plan.
 *
 * @param plan The plan.
 * @param output The index of the output.
 * @return operand_core Its core.
 */
operand_core get_output_core(
	const slice_insertion_layout_plan &plan,
	std::size_t output
) noexcept;

/**
 * @brief Get the core of an input of a slice_insertion_layout_plan.
 *
 * @param plan The plan.
 * @param input The index of the input.
 * @return operand_core Its core.
 */
operand_core get_input_core(
	const slice_insertion_layout_plan &plan,
	std::size_t input
) noexcept;

} // namespace cpu
} // namespace rexlib
