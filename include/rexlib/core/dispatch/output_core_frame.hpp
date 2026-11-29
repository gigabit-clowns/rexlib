// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/layout/core_frame.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{

/**
 * @brief Split the axes of the outputs of an operation into their core and
 * their batch axes.
 *
 * The core axes are the ones the operation names, or its trailing ones,
 * as its shape rule places them.
 *
 * @tparam Op The operation. Its shape rule names the core axes, or places
 * them last, and then the core of its first output has a fixed number of
 * axes.
 * @param operation The operation.
 * @param output_descriptors The output operand descriptors. At least one.
 * @return core_frame The frame of the first output.
 */
template <typename Op>
core_frame make_output_core_frame(
	const Op &operation,
	span<const operand_descriptor> output_descriptors
);

} // namespace rexlib

#include "output_core_frame.inl"
