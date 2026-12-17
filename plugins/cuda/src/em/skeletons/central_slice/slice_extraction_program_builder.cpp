// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_program_builder.hpp"
#include "coarse_weight_probe.hpp"
#include "prepare_slice_volume.hpp"
#include "prepared_volumes.hpp"
#include "slice_extraction_keys.hpp"
#include "slice_extraction_launchers.hpp"
#include "slice_extraction_program.hpp"
#include "slice_window_arguments.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/find_device_table.hpp"
#include "../../../skeletons/batched_core/make_batched_core_layout_plan.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

backend_priority slice_extraction_program_builder::get_suitability(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	const auto result = base_type::get_suitability(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
	if (result == backend_priority::unsupported)
	{
		return result;
	}

	// The base checked that the operation is an extraction.
	const auto &extraction =
		static_cast<const em::extract_slices_operation&>(operation);
	if (
		get_window_tap_count(extraction.get_window()) >
		REXLIB_CUDA_MAX_WINDOW_TAPS
	)
	{
		return backend_priority::unsupported;
	}

	const auto plan = make_batched_core_layout_plan(
		extraction,
		output_descriptors,
		input_descriptors
	);
	const auto volume_extent = plan.get_input_core_extents(0)[0];
	if (!can_prepare_volumes(volume_extent))
	{
		return backend_priority::unsupported;
	}

	return can_walk_cores(
		plan,
		output_descriptors.size(),
		input_descriptors.size()
	) ? result : backend_priority::unsupported;
}

slice_extraction_plan slice_extraction_program_builder::make_plan(
	const em::extract_slices_operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	const auto plan = make_batched_core_layout_plan(
		operation,
		output_descriptors,
		input_descriptors
	);
	std::vector<std::size_t> output_element_sizes;
	for (const auto &descriptor : output_descriptors)
	{
		output_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}
	std::vector<std::size_t> input_element_sizes;
	for (const auto &descriptor : input_descriptors)
	{
		input_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}

	return {
		core_map_plan(
			plan,
			make_span(output_element_sizes),
			make_span(input_element_sizes)
		),
		input_descriptors[0]
	};
}

std::shared_ptr<program> slice_extraction_program_builder::make_program(
	const em::extract_slices_operation &operation,
	slice_extraction_plan &plan,
	numerical_type real_type,
	std::size_t type_index,
	command_queue &queue,
	program_cache *cache
) const
{
	core_map_build_context context(plan.map, queue, cache);
	const auto ordinal = context.get_ordinal();

	const auto &window = operation.get_window();
	const auto *table = can_use_coarse_weights(
		operation.get_weight_precision(),
		window.get_profile(),
		real_type,
		cache,
		ordinal
	)
		? &slice_extraction_launchers::get_coarse()
		: slice_extraction_launchers::find(
			window.get_profile(),
			get_window_tap_count(window)
		);
	const auto binder = table != nullptr ? (*table)[type_index] : nullptr;
	if (binder == nullptr)
	{
		throw std::logic_error(
			"slice_extraction_program_builder: No launcher for the element "
			"types of the operands."
		);
	}

	auto device_window =
		make_device_slice_window(window, real_type, cache, ordinal);
	if (device_window.table != nullptr)
	{
		context.hold(std::move(device_window.table));
	}
	auto launcher = binder(device_window.arguments);

	const auto volume_extent = static_cast<std::size_t>(
		plan.map.get_batched_core_plan().get_input_core(0).get_extent(0)
	);
	std::shared_ptr<const device_table> phases;
	if (volume_extent % 2 != 0)
	{
		phases = find_device_table<double>(
			cache,
			std::make_unique<slice_volume_phases_key>(ordinal, volume_extent),
			ordinal,
			[volume_extent] { return make_slice_volume_phases(volume_extent); }
		);
	}

	return std::make_shared<slice_extraction_program>(
		std::move(plan.map),
		std::move(launcher),
		context.take_tables(),
		find_prepared_volumes(cache, ordinal),
		std::move(phases),
		std::move(plan.volume)
	);
}

} // namespace cuda
} // namespace rexlib
