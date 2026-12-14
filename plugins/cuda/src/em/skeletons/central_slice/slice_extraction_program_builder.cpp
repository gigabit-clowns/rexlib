// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_program_builder.hpp"
#include "coarse_weight_probe.hpp"
#include "prepare_slice_volume.hpp"
#include "prepared_volumes.hpp"
#include "slice_extraction_keys.hpp"
#include "slice_extraction_launchers.hpp"
#include "slice_extraction_program.hpp"
#include "volume_texture.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/find_device_table.hpp"
#include "../../../skeletons/batched_core/make_batched_core_layout_plan.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The voxels a window weighs along each axis.
std::size_t get_tap_count(const em::gridding_window &window)
{
	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return 1;
	case em::gridding_profile::triangle:
		return 2;
	case em::gridding_profile::kaiser_bessel:
	default:
		// As kaiser_bessel_table::get_tap_count.
		return static_cast<std::size_t>(
			std::ceil(2.0 * window.get_half_width())
		);
	}
}

/// Whether the prepared form of a volume of an extent has fewer than 2^32
/// elements.
bool can_prepare(std::size_t extent)
{
	const auto shape = volume_texture::get_shape(extent);
	const auto limit = std::uint64_t(1) << 32;
	return static_cast<std::uint64_t>(shape[0]) * shape[1] * shape[2] < limit;
}

template <typename T>
std::vector<T> convert(const std::vector<double> &values)
{
	std::vector<T> result(values.size());
	std::transform(
		values.begin(),
		values.end(),
		result.begin(),
		[] (double value) { return static_cast<T>(value); }
	);
	return result;
}

/// The arguments of the kernels: the table of a Kaiser-Bessel window, put
/// on the device in the element type of the transforms.
slice_extraction_arguments make_arguments(
	const em::gridding_window &window,
	numerical_type real_type,
	core_map_build_context &context
)
{
	slice_extraction_arguments arguments{ nullptr, 0, 0.0, 0.0 };
	if (window.get_profile() != em::gridding_profile::kaiser_bessel)
	{
		return arguments;
	}

	const auto table = em::make_kaiser_bessel_table(
		window.get_half_width(),
		window.get_shape()
	);
	const auto ordinal = context.get_ordinal();
	auto key = std::make_unique<kaiser_bessel_table_key>(
		ordinal,
		window.get_half_width(),
		window.get_shape(),
		real_type
	);
	const auto device_values = real_type == numerical_type::float32
		? find_device_table<float>(
			context.get_cache(),
			std::move(key),
			ordinal,
			[&table] { return convert<float>(table.get_values()); }
		)
		: find_device_table<double>(
			context.get_cache(),
			std::move(key),
			ordinal,
			[&table] { return table.get_values(); }
		);

	arguments.window_table = context.hold(device_values);
	arguments.step_count = table.get_step_count();
	arguments.scale = table.get_scale();
	arguments.half_width = table.get_half_width();
	return arguments;
}

/// Whether an extraction can read with the hardware's weights: it asks for
/// coarse ones with the linear window in complex64, and the device passed
/// the probe. Probes the device the first time, for a cache.
bool can_use_coarse_weights(
	const em::extract_slices_operation &operation,
	numerical_type real_type,
	program_cache *cache,
	int ordinal
)
{
	const auto profile = operation.get_window().get_profile();
	return operation.get_weight_precision() == em::weight_precision::coarse &&
		profile == em::gridding_profile::triangle &&
		real_type == numerical_type::float32 &&
		find_coarse_weight_probe(cache, ordinal)->passes;
}

/// The prepared volumes of a device: the cache's, or the program's own.
std::shared_ptr<prepared_volumes> find_prepared_volumes(
	program_cache *cache,
	int ordinal
)
{
	if (cache != nullptr)
	{
		const prepared_volumes_key key(ordinal);
		if (const auto found = cache->touch(key))
		{
			return std::static_pointer_cast<prepared_volumes>(found);
		}
	}

	auto result = std::make_shared<prepared_volumes>(ordinal);
	if (cache != nullptr)
	{
		cache->store(std::make_unique<prepared_volumes_key>(ordinal), result);
	}
	return result;
}

} // anonymous namespace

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
	if (get_tap_count(extraction.get_window()) > REXLIB_CUDA_MAX_WINDOW_TAPS)
	{
		return backend_priority::unsupported;
	}

	const auto plan = make_batched_core_layout_plan(
		extraction,
		output_descriptors,
		input_descriptors
	);
	const auto volume_extent = plan.get_input_core_extents(0)[0];
	if (!can_prepare(volume_extent))
	{
		return backend_priority::unsupported;
	}

	return can_walk_cores(
		plan,
		output_descriptors.size(),
		input_descriptors.size()
	) ? result : backend_priority::unsupported;
}

core_map_plan slice_extraction_program_builder::make_plan(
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

	return core_map_plan(
		plan,
		make_span(output_element_sizes),
		make_span(input_element_sizes)
	);
}

std::shared_ptr<program> slice_extraction_program_builder::make_program(
	const em::extract_slices_operation &operation,
	core_map_plan &plan,
	numerical_type real_type,
	std::size_t type_index,
	command_queue &queue,
	program_cache *cache
) const
{
	core_map_build_context context(plan, queue, cache);
	const auto ordinal = context.get_ordinal();

	const auto &window = operation.get_window();
	const auto *table = can_use_coarse_weights(
		operation,
		real_type,
		cache,
		ordinal
	)
		? &slice_extraction_launchers::get_coarse()
		: slice_extraction_launchers::find(
			window.get_profile(),
			get_tap_count(window)
		);
	const auto binder = table != nullptr ? (*table)[type_index] : nullptr;
	if (binder == nullptr)
	{
		throw std::logic_error(
			"slice_extraction_program_builder: No launcher for the element "
			"types of the operands."
		);
	}

	auto launcher = binder(make_arguments(window, real_type, context));

	const auto volume_extent = static_cast<std::size_t>(
		plan.get_batched_core_plan().get_input_core(0).get_extent(0)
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

	const auto volume_type = real_type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	return std::make_shared<slice_extraction_program>(
		std::move(plan),
		std::move(launcher),
		context.take_tables(),
		find_prepared_volumes(cache, ordinal),
		std::move(phases),
		volume_type
	);
}

} // namespace cuda
} // namespace rexlib
