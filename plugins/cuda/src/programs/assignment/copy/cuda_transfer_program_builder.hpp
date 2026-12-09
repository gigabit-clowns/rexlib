// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../dispatch/cuda_program_builder.hpp"

namespace rexlib
{
namespace cuda
{

/**
 * @brief Base of the builders of programs that move data between a CUDA
 * device and host memory it does not reach.
 *
 * Suitable where @ref cuda_program_builder is, and also for operands in
 * host memory that only the host reaches, such as the CPU's: a program
 * reaches those through host steps, staging them in page locked memory. So
 * it is not suitable for them where the device does not reach page locked
 * memory either.
 */
class cuda_transfer_program_builder
	: public cuda_program_builder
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
