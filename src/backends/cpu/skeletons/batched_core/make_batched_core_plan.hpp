// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Split every operand of an operation into its batch axes and its
 * core.
 *
 * @tparam Op The operation. Its shape rule names its core axes, or places
 * them last with a fixed number of them.
 * @tparam CoreIndexing The index within the core the plan carries:
 * no_index_tag, linear_index_tag or multidimensional_index_tag.
 * @param operation The operation.
 * @param output_descriptors The output operand descriptors.
 * @param input_descriptors The input operand descriptors.
 * @return batched_core_layout_plan The planned iteration.
 */
template <typename Op, typename CoreIndexing>
batched_core_layout_plan make_batched_core_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
);

} // namespace cpu
} // namespace rexlib

#include "make_batched_core_plan.inl"
