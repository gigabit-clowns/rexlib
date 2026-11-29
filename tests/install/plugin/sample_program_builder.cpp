// SPDX-License-Identifier: GPL-3.0-only

#include "sample_program_builder.hpp"

#include "sample_command_queue.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/memory_resource.hpp>
#include <rexlib/core/hardware/memory_resource_kind.hpp>

#include <algorithm>

namespace sample
{

namespace
{

bool has_host_accessible_memory(
	const rexlib::operand_descriptor &descriptor
) noexcept
{
	const auto *resource = descriptor.get_memory_resource();
	return resource != nullptr &&
		rexlib::is_host_accessible(resource->get_kind());
}

} // anonymous namespace

rexlib::backend_priority sample_program_builder::get_suitability(
	const rexlib::operation & /*operation*/,
	rexlib::span<const rexlib::operand_descriptor> output_descriptors,
	rexlib::span<const rexlib::operand_descriptor> input_descriptors,
	rexlib::command_queue &queue
) const
{
	if (dynamic_cast<const sample_command_queue*>(&queue) == nullptr)
	{
		return rexlib::backend_priority::unsupported;
	}

	const auto host_accessible =
		std::all_of(
			output_descriptors.begin(),
			output_descriptors.end(),
			has_host_accessible_memory
		) &&
		std::all_of(
			input_descriptors.begin(),
			input_descriptors.end(),
			has_host_accessible_memory
		);
	if (!host_accessible)
	{
		return rexlib::backend_priority::unsupported;
	}

	return rexlib::backend_priority::normal;
}

} // namespace sample
