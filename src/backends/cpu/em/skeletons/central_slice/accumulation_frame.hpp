// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/batch_frame.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Make the frame of a call whose first inputs are the accumulators
 * of its outputs.
 *
 * The operands of the frame are the inputs and then the outputs. An output
 * has the core rank of its accumulator, the input at its position.
 *
 * @param output_descriptors The outputs. No more than the inputs.
 * @param input_descriptors The inputs.
 * @param input_core_ranks The number of trailing core axes of each input.
 * @return batch_frame The frame.
 *
 * @throws std::invalid_argument When an operand has fewer axes than its
 * core.
 * @throws broadcast_error When the batch axes do not broadcast together.
 */
batch_frame make_accumulation_frame(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks
);

} // namespace cpu
} // namespace rexlib
