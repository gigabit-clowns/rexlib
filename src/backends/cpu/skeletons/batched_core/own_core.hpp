// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Split the core of its own off an input, leaving its batch axes.
 *
 * An input whose core is not the core of the outputs has a core of its own.
 * It lies where the shape rule places the cores:
 *
 * - On the trailing axes of the input. The axes before them are its batch
 *   axes.
 * - On the core axes of the frame, when the operation names them. The input
 *   is aligned to the end of the frame, and its other axes are its batch
 *   axes.
 *
 * A core without axes leaves every axis of the input as a batch axis,
 * wherever the cores are placed.
 *
 * @param frame The core axes and the batch axes of the result.
 * @param layout The layout of the input.
 * @param core The core of the input, as the shape rule declares it.
 * @param placement Where the shape rule places the cores.
 * @param own_core Receives the core, of three axes at most.
 * @return strided_layout The batch axes of the input, at its offset. Under
 * named axes it has one axis per batch axis of the frame.
 * @throws std::invalid_argument When the core leads with a run of axes, or
 * when the input does not have the axes of its core.
 */
strided_layout split_own_core(
	const core_frame &frame,
	const strided_layout &layout,
	const core_dimensions_descriptor &core,
	core_placement placement,
	operand_core &own_core
);

} // namespace cpu
} // namespace rexlib
