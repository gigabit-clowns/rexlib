// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_builder.hpp>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Base of the builders of programs that run on a CUDA device.
 *
 * Suitable for a queue of this backend whose device reaches the memory of
 * every operand, directly or across the bus (@ref memory_reach). So it serves
 * the device's own memory and this backend's page locked memory, but no
 * pageable memory and no other device's.
 *
 * A builder whose program cannot work on memory reached across the bus
 * narrows this in a base of its own.
 */
class cuda_program_builder
	: public program_builder
{
public:
	backend_priority get_suitability(
		const operation &operation,
		span<const operand_descriptor> output_descriptors,
		span<const operand_descriptor> input_descriptors,
		command_queue &queue
	) const override;
};

} // namespace cuda
} // namespace rexlib
