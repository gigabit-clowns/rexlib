// SPDX-License-Identifier: GPL-3.0-only

#include "cuda_transfer_program_builder.hpp"

#include "../../../dispatch/memory_reach.hpp"
#include "../../../hardware/cuda_command_queue.hpp"
#include "../../../hardware/pinned_memory_resource.hpp"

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
	int ordinal,
	bool stages
) noexcept
{
	return std::all_of(
		descriptors.begin(),
		descriptors.end(),
		[ordinal, stages] (const operand_descriptor &descriptor)
		{
			switch (reach_memory(descriptor.get_memory_resource(), ordinal))
			{
			case memory_reach::direct:
			case memory_reach::over_bus:
				return true;
			case memory_reach::host_only:
				return stages;
			default:
				return false;
			}
		}
	);
}

} // anonymous namespace

backend_priority cuda_transfer_program_builder::get_suitability(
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

	// Host memory out of the device's reach is staged in page locked memory,
	// which the device has to reach then.
	const auto pinned_kind = pinned_memory_resource::get().get_kind();
	const bool stages =
		reach_pinned_memory(pinned_kind) != memory_reach::host_only;

	const auto ordinal = cuda_queue->get_ordinal();
	if (!reaches_operands(output_descriptors, ordinal, stages) ||
		!reaches_operands(input_descriptors, ordinal, stages))
	{
		return backend_priority::unsupported;
	}

	return backend_priority::normal;
}

} // namespace cuda
} // namespace rexlib
