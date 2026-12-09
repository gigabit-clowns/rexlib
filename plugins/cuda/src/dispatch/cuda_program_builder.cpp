// SPDX-License-Identifier: GPL-3.0-only

#include "cuda_program_builder.hpp"

#include "memory_reach.hpp"

#include "../hardware/cuda_command_queue.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>

#include <algorithm>

namespace rexlib
{
namespace cuda
{

namespace
{

bool reaches_operands(
	span<const operand_descriptor> descriptors,
	int ordinal
) noexcept
{
	return std::all_of(
		descriptors.begin(),
		descriptors.end(),
		[ordinal] (const operand_descriptor &descriptor)
		{
			const auto reach =
				reach_memory(descriptor.get_memory_resource(), ordinal);
			return reach == memory_reach::direct ||
				reach == memory_reach::over_bus;
		}
	);
}

} // anonymous namespace

backend_priority cuda_program_builder::get_suitability(
	const operation& /*operation*/,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	const auto *cuda_queue = cuda_command_queue::try_cast(queue);
	if (!cuda_queue)
	{
		return backend_priority::unsupported;
	}

	const auto ordinal = cuda_queue->get_ordinal();
	if (!reaches_operands(output_descriptors, ordinal) ||
		!reaches_operands(input_descriptors, ordinal))
	{
		return backend_priority::unsupported;
	}

	return backend_priority::normal;
}

} // namespace cuda
} // namespace rexlib
