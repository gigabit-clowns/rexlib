// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "fourier_scale_launch_table.hpp"

#include "../../loops/kernel_layout.hpp"
#include "../../programs/assignment/copy/copy_launch_table.hpp"

namespace rexlib
{
namespace cuda
{

class launch_context;

/**
 * @brief Copy every element of a layout of two operands, converting it.
 *
 * @param launcher The copy, for the types of the two operands.
 * @param layout The destination first, the source second.
 * @param destination The start of the destination's buffer.
 * @param source The start of the source's buffer.
 * @param context Where the copy is issued.
 *
 * @throws error If a launch fails.
 */
void run_fourier_copy(
	copy_launcher launcher,
	const kernel_layout &layout,
	void *destination,
	const void *source,
	const launch_context &context
);

/**
 * @brief Scale every element of a layout of two operands.
 *
 * @param launcher The scaling, for the complex type of the operands.
 * @param layout The destination first, the source second.
 * @param destination The start of the destination's buffer.
 * @param source The start of the source's buffer.
 * @param factor The factor.
 * @param context Where the scaling is issued.
 *
 * @throws error If a launch fails.
 */
void run_fourier_scale(
	fourier_scale_launcher launcher,
	const kernel_layout &layout,
	void *destination,
	const void *source,
	double factor,
	const launch_context &context
);

} // namespace cuda
} // namespace rexlib
