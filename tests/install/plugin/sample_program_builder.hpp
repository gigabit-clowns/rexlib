// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_builder.hpp>

namespace sample
{

/**
 * @brief Base of the program builders of the sample backend.
 *
 * It is suitable for a sample_command_queue and operands in host accessible
 * memory.
 */
class sample_program_builder
	: public rexlib::program_builder
{
public:
	rexlib::backend_priority get_suitability(
		const rexlib::operation &operation,
		rexlib::span<const rexlib::operand_descriptor> output_descriptors,
		rexlib::span<const rexlib::operand_descriptor> input_descriptors,
		rexlib::command_queue &queue
	) const override;
};

} // namespace sample
