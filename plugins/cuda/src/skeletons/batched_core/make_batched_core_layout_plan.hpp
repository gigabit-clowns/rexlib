// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Split every operand of an operation into its batch axes and its
 * core, as the shape rule of the operation places them, without an index.
 *
 * @tparam Op The operation.
 * @param operation The operation.
 * @param output_descriptors The descriptors of the outputs.
 * @param input_descriptors The descriptors of the inputs.
 * @return batched_core_layout_plan The plan.
 * @throws std::invalid_argument As @ref batched_core_layout_plan does.
 */
template <typename Op>
batched_core_layout_plan make_batched_core_layout_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
);

} // namespace cuda
} // namespace rexlib

#include "make_batched_core_layout_plan.inl"
