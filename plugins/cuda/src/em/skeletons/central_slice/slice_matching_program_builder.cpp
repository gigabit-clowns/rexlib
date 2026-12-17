// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_program_builder.hpp"
#include "coarse_weight_probe.hpp"
#include "prepare_slice_volume.hpp"
#include "prepared_volumes.hpp"
#include "slice_extraction_keys.hpp"
#include "slice_samples.hpp"
#include "slice_window_arguments.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/find_device_table.hpp"
#include "../../../hardware/cuda_command_queue.hpp"
#include "../../../hardware/device_table.hpp"

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The threads of a block that takes a sample a thread.
constexpr std::int64_t sample_block_size = 256;

/// Where each element of an input starts in it, in bytes.
std::vector<std::int64_t> list_element_offsets(
	const slice_matching_layout_plan &plan,
	std::size_t input,
	std::size_t element_size
)
{
	const auto &layout = plan.get_input_layout(input);
	std::vector<std::int64_t> result(layout.compute_element_count());
	joint_cursor cursor;
	for (std::size_t element = 0; element < result.size(); ++element)
	{
		layout.seek(cursor, element);
		result[element] = static_cast<std::int64_t>(cursor.get_offsets()[0]) *
			static_cast<std::int64_t>(element_size);
	}
	return result;
}

/// The table of a host array on a device.
template <typename T>
std::shared_ptr<const device_table> make_table(
	int ordinal,
	const std::vector<T> &values
)
{
	return std::make_shared<const device_table>(
		ordinal,
		values.data(),
		values.size() * sizeof(T)
	);
}

} // anonymous namespace

slice_matching_build make_slice_matching_build(
	const slice_matching_layout_plan &plan,
	const slice_matching_inputs &inputs,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	const slice_matching_limits &limits
)
{
	if (output_descriptors.size() != 1)
	{
		throw std::invalid_argument(
			"make_slice_matching_build: A matching has one output."
		);
	}

	const auto real_type = output_descriptors[0].get_data_type();
	const auto real_size = get_size(real_type);
	const slice_matching_layout layout(
		plan,
		inputs,
		real_size,
		slice_matching_launchers::get_tiles(real_type),
		limits.part_samples,
		limits.scratch_bytes
	);

	slice_matching_build result{};
	result.inputs = inputs;
	result.real_type = real_type;
	result.volume = input_descriptors[inputs.volume];
	const auto size_of = [&input_descriptors] (std::size_t input)
	{
		return input == slice_matching_inputs::none
			? std::size_t(0)
			: get_size(input_descriptors[input].get_data_type());
	};
	const auto core_of = [&plan, &size_of] (std::size_t input)
	{
		return input == slice_matching_inputs::none
			? device_core()
			: make_device_core(
				plan.get_input_core_extents(input),
				plan.get_input_core_strides(input),
				size_of(input)
			);
	};

	// The table counts samples; the kernels read bytes.
	const auto values = layout.get_offsets();
	result.offsets.assign(values.begin(), values.end());
	const std::size_t sizes[] = {
		size_of(inputs.prior),
		real_size,
		size_of(inputs.image),
		size_of(inputs.transfer),
		size_of(inputs.radial),
		size_of(inputs.shift),
		size_of(inputs.transform)
	};
	for (std::size_t i = 0; i < result.offsets.size(); ++i)
	{
		const auto column = i % slice_matching_column_count;
		if (column < sizeof(sizes) / sizeof(sizes[0]))
		{
			result.offsets[i] *= static_cast<std::int64_t>(sizes[column]);
		}
	}
	result.radial_offsets =
		list_element_offsets(plan, inputs.radial, size_of(inputs.radial));
	result.volume_offsets =
		list_element_offsets(plan, inputs.volume, size_of(inputs.volume));
	result.volume_core = core_of(inputs.volume);

	auto &operands = result.operands;
	operands.image_core = core_of(inputs.image);
	operands.transfer_core = core_of(inputs.transfer);
	operands.radial_core = core_of(inputs.radial);
	operands.shift_core = core_of(inputs.shift);
	operands.transform_core = core_of(inputs.transform);
	const slice_matching_group groups[4] = {
		slice_matching_group::pairing,
		slice_matching_group::columns,
		slice_matching_group::images,
		slice_matching_group::shifts
	};
	for (const auto group : groups)
	{
		const auto index = static_cast<std::size_t>(group);
		operands.starts[index] = layout.get_start(group);
		operands.counts[index] = layout.get_count(group);
		operands.reduced_counts[index] = layout.get_reduced_count(group);
	}
	const auto tile = layout.get_tile();
	const auto padded_sample_count = layout.get_padded_sample_count();
	const auto part_count = layout.get_part_count();
	operands.radial_count = layout.get_radial_count();
	operands.image_span = layout.get_image_span();
	operands.row_group_images =
		static_cast<std::int32_t>(layout.get_row_group_images());
	operands.span_row_groups =
		(operands.image_span + operands.row_group_images - 1) /
		operands.row_group_images;
	operands.tile_rows = tile.rows;
	operands.tile_columns = tile.columns;
	operands.part_samples =
		static_cast<std::int32_t>(layout.get_part_samples());
	operands.slice_extent = static_cast<std::int32_t>(plan.get_slice_extent());
	operands.volume_extent =
		static_cast<std::int32_t>(plan.get_volume_extent());
	operands.row_phases = layout.has_row_phases() ? 1 : 0;
	operands.accumulates = layout.accumulates() ? 1 : 0;
	result.scratch = layout.get_scratch_sizes();

	// A block takes a stride of samples a thread along the second axis of
	// its grid, and a part along the third.
	result.fits_grids =
		plan.get_slice_extent() <= slice_samples::max_extent &&
		(padded_sample_count + sample_block_size - 1) / sample_block_size <=
			slice_matching_layout::max_grid_extent &&
		part_count <= slice_matching_layout::max_grid_extent;
	if (result.fits_grids)
	{
		operands.sample_count =
			static_cast<std::int32_t>(layout.get_sample_count());
		operands.padded_sample_count =
			static_cast<std::int32_t>(padded_sample_count);
		operands.part_count = static_cast<std::int32_t>(part_count);
	}

	for (const auto &run : layout.get_runs())
	{
		const auto first_image = layout.get_first_image(run.first_row_group);
		slice_matching_device_run ranges{};
		ranges.first_pairing = run.first_pairing;
		ranges.pairing_count = run.pairing_count;
		ranges.first_column = run.first_column;
		ranges.column_count = run.column_count;
		ranges.first_row_group = run.first_row_group;
		ranges.row_group_count = run.row_group_count;
		ranges.first_image = first_image;
		ranges.image_count = layout.get_first_image(
			run.first_row_group + run.row_group_count
		) - first_image;
		result.runs.push_back({ ranges, run.extracts });
	}
	return result;
}

bool can_match_slices(
	const em::gridding_window &window,
	const slice_matching_build &build
)
{
	return get_window_tap_count(window) <= REXLIB_CUDA_MAX_WINDOW_TAPS &&
		can_prepare_volumes(
			static_cast<std::size_t>(build.operands.volume_extent)
		) &&
		build.fits_grids;
}

std::shared_ptr<program> make_slice_matching_program(
	const em::gridding_window &window,
	em::weight_precision precision,
	slice_matching_build &build,
	slice_matching_rows_launcher rows,
	std::vector<unsigned char> parameters,
	command_queue &queue,
	program_cache *cache
)
{
	const auto real_type = build.real_type;
	const auto ordinal = cuda_command_queue::cast(queue).get_ordinal();
	// Without slices nothing is extracted, and the device is not probed.
	const auto coarse = !build.runs.empty() && can_use_coarse_weights(
		precision,
		window.get_profile(),
		real_type,
		cache,
		ordinal
	);
	const slice_matching_program_launchers launchers{
		slice_matching_launchers::find(real_type),
		coarse
			? slice_matching_launchers::get_coarse_extract()
			: slice_matching_launchers::find_extract(
				real_type,
				window.get_profile(),
				get_window_tap_count(window)
			),
		rows
	};
	if (launchers.stages == nullptr || launchers.extract == nullptr)
	{
		throw std::logic_error(
			"make_slice_matching_program: No stages for the window and the "
			"element types of the operands."
		);
	}

	slice_matching_tables tables;
	tables.offsets = make_table(ordinal, build.offsets);
	slice_window_arguments window_arguments{};
	const auto volume_type = build.volume.get_data_type();
	slice_matching_volumes volumes{
		nullptr,
		{
			std::move(build.volume),
			std::move(build.volume_offsets),
			static_cast<std::size_t>(build.operands.volume_extent),
			volume_type
		},
		build.volume_core
	};
	if (!build.runs.empty())
	{
		tables.radial_offsets = make_table(ordinal, build.radial_offsets);

		const auto extent =
			static_cast<std::size_t>(build.operands.slice_extent);
		const auto padded_sample_count =
			static_cast<std::size_t>(build.operands.padded_sample_count);
		using which = slice_samples_key::table;
		tables.samples = find_device_table<slice_sample>(
			cache,
			std::make_unique<slice_samples_key>(ordinal, extent, which::samples),
			ordinal,
			[extent, padded_sample_count]
			{
				// The samples past the last stand for no frequency.
				const slice_samples table(extent);
				const auto samples = table.get_samples();
				std::vector<slice_sample> values(
					samples.begin(),
					samples.end()
				);
				values.resize(padded_sample_count);
				return values;
			}
		);
		tables.shell_ends = find_device_table<std::int32_t>(
			cache,
			std::make_unique<slice_samples_key>(
				ordinal, extent, which::shell_ends
			),
			ordinal,
			[extent]
			{
				const slice_samples table(extent);
				const auto ends = table.get_shell_ends();
				return std::vector<std::int32_t>(ends.begin(), ends.end());
			}
		);

		auto device_window =
			make_device_slice_window(window, real_type, cache, ordinal);
		window_arguments = device_window.arguments;
		tables.window = std::move(device_window.table);

		const auto volume_extent = volumes.source.extent;
		if (volume_extent % 2 != 0)
		{
			tables.volume_phases = find_device_table<double>(
				cache,
				std::make_unique<slice_volume_phases_key>(
					ordinal, volume_extent
				),
				ordinal,
				[volume_extent]
				{
					return make_slice_volume_phases(volume_extent);
				}
			);
		}
		volumes.prepared = find_prepared_volumes(cache, ordinal);
	}

	return std::make_shared<slice_matching_program>(
		build.operands,
		build.inputs,
		std::move(build.runs),
		build.scratch,
		launchers,
		window_arguments,
		std::move(parameters),
		std::move(tables),
		std::move(volumes)
	);
}

} // namespace cuda
} // namespace rexlib
