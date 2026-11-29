// SPDX-License-Identifier: GPL-3.0-only

#include "sample_arange_program_builder.hpp"

#include "sample_program_builder_registry.hpp"

#include <rexlib/core/dispatch/program_builder_registration.hpp>

namespace sample
{

namespace
{

const rexlib::program_builder_registration<sample_arange_program_builder>
	registration(get_sample_program_builder_registry());

} // anonymous namespace

rexlib::strided_layout sample_arange_program_builder::make_plan(
	const rexlib::ops::arange_operation & /*operation*/,
	rexlib::span<const rexlib::operand_descriptor> output_descriptors,
	rexlib::span<const rexlib::operand_descriptor> /*input_descriptors*/
) const
{
	return output_descriptors[0].get_layout();
}

} // namespace sample
