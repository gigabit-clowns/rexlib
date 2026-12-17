// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_program_builder.hpp"
#include "slice_extraction_keys.hpp"
#include "slice_insertion_offsets.hpp"
#include "slice_insertion_program.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/find_device_table.hpp"
#include "../../../hardware/cuda_command_queue.hpp"

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The voxels a window places a sample on along each axis.
std::int32_t get_tap_count(const em::gridding_window &window)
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
		return static_cast<std::int32_t>(
			std::ceil(2.0 * window.get_half_width())
		);
	}
}

/// The half-width of a window, in voxels.
double get_half_width(const em::gridding_window &window)
{
	switch (window.get_profile())
	{
	case em::gridding_profile::box:
		return 0.5;
	case em::gridding_profile::triangle:
		return 1.0;
	case em::gridding_profile::kaiser_bessel:
	default:
		return window.get_half_width();
	}
}

template <typename T>
std::vector<T> convert(const std::vector<double> &values)
{
	return std::vector<T>(values.begin(), values.end());
}

/// The window as the gather places with it, with its table on the device
/// for a Kaiser-Bessel window.
slice_insertion_window make_window(
	const em::gridding_window &window,
	numerical_type real_type,
	int ordinal,
	program_cache *cache,
	std::vector<std::shared_ptr<const device_table>> &tables
)
{
	slice_insertion_window result{};
	result.tap_count = get_tap_count(window);
	result.half_width = get_half_width(window);
	result.reach = result.tap_count - result.half_width;
	if (window.get_profile() != em::gridding_profile::kaiser_bessel)
	{
		return result;
	}

	const auto table = em::make_kaiser_bessel_table(
		window.get_half_width(),
		window.get_shape()
	);
	auto key = std::make_unique<kaiser_bessel_table_key>(
		ordinal,
		window.get_half_width(),
		window.get_shape(),
		real_type
	);
	auto values = real_type == numerical_type::float32
		? find_device_table<float>(
			cache,
			std::move(key),
			ordinal,
			[&table] { return convert<float>(table.get_values()); }
		)
		: find_device_table<double>(
			cache,
			std::move(key),
			ordinal,
			[&table] { return table.get_values(); }
		);
	result.table = values->get_data();
	result.step_count = table.get_step_count();
	result.scale = table.get_scale();
	result.half_width = table.get_half_width();
	tables.push_back(std::move(values));
	return result;
}

/// The bytes of scratch an entry of a run takes, its alignment aside.
std::int64_t get_entry_size(
	std::int64_t slice_extent,
	std::int64_t real_size,
	std::int64_t geometry_size
)
{
	const auto layout =
		make_slice_insertion_scratch(slice_extent, 1, real_size, geometry_size);
	return geometry_size +
		layout.slice_size * 3 * real_size +
		slice_extent * 3 * real_size +
		layout.shell_stride;
}

} // anonymous namespace

slice_insertion_build make_slice_insertion_build(
	const slice_insertion_layout_plan &plan,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	const auto input_count = input_descriptors.size();
	const auto output_count = output_descriptors.size();
	if (input_count > max_insertion_inputs || output_count != 2)
	{
		throw std::invalid_argument(
			"make_slice_insertion_build: An insertion has two outputs and at "
			"most max_insertion_inputs inputs."
		);
	}

	slice_insertion_build result{};
	auto &operands = result.operands;
	std::vector<std::int64_t> input_sizes(input_count);
	for (std::size_t input = 0; input < input_count; ++input)
	{
		const auto size = get_size(input_descriptors[input].get_data_type());
		input_sizes[input] = static_cast<std::int64_t>(size);
		operands.input_cores[input] = make_device_core(
			plan.get_input_core_extents(input),
			plan.get_input_core_strides(input),
			size
		);
	}
	std::int64_t output_sizes[2];
	for (std::size_t output = 0; output < 2; ++output)
	{
		const auto size = get_size(output_descriptors[output].get_data_type());
		output_sizes[output] = static_cast<std::int64_t>(size);
		operands.output_cores[output] = make_device_core(
			plan.get_output_core_extents(output),
			plan.get_output_core_strides(output),
			size
		);
	}

	const slice_insertion_offsets offsets(plan, input_count, output_count);
	const auto values = offsets.get_values();
	result.offsets.assign(values.begin(), values.end());
	const insertion_group groups[4] = {
		insertion_group::kept,
		insertion_group::slice,
		insertion_group::image,
		insertion_group::shift
	};
	for (const auto group : groups)
	{
		const auto start = offsets.get_start(group);
		const auto width = offsets.get_width(group);
		for (std::size_t row = 0; row < offsets.get_count(group); ++row)
		{
			for (std::size_t column = 0; column < width; ++column)
			{
				const auto size = column < input_count
					? input_sizes[column]
					: output_sizes[column - input_count];
				result.offsets[start + row * width + column] *= size;
			}
		}
	}

	operands.kept_start = static_cast<std::int64_t>(
		offsets.get_start(insertion_group::kept)
	);
	operands.slice_start = static_cast<std::int64_t>(
		offsets.get_start(insertion_group::slice)
	);
	operands.image_start = static_cast<std::int64_t>(
		offsets.get_start(insertion_group::image)
	);
	operands.shift_start = static_cast<std::int64_t>(
		offsets.get_start(insertion_group::shift)
	);
	operands.input_count = static_cast<std::int32_t>(input_count);
	operands.slice_count = static_cast<std::int64_t>(plan.get_slice_count());
	operands.image_count = static_cast<std::int64_t>(plan.get_image_count());
	operands.shift_count = static_cast<std::int64_t>(plan.get_shift_count());
	operands.slice_extent = static_cast<std::int32_t>(plan.get_slice_extent());
	operands.volume_extent =
		static_cast<std::int32_t>(plan.get_volume_extent());
	result.kept_count = static_cast<std::int64_t>(plan.get_kept_count());
	return result;
}

bool can_insert_slices(
	const em::gridding_window &window,
	const slice_insertion_build &build
)
{
	if (
		get_tap_count(window) >
		static_cast<std::int32_t>(REXLIB_CUDA_MAX_WINDOW_TAPS)
	)
	{
		return false;
	}
	const auto n = static_cast<std::int64_t>(build.operands.slice_extent);
	const auto chunks =
		(n * (n / 2 + 1) + insertion_block_size - 1) / insertion_block_size;
	return chunks <= 65535;
}

std::shared_ptr<program> make_slice_insertion_program(
	const em::gridding_window &window,
	const slice_insertion_build &build,
	numerical_type real_type,
	slice_insertion_prepare_launcher prepare,
	std::vector<unsigned char> parameters,
	command_queue &queue,
	program_cache *cache
)
{
	const auto even = build.operands.volume_extent % 2 == 0;
	const auto gather = slice_insertion_gather_launchers::find(
		window.get_profile(),
		real_type,
		even
	);
	if (gather == nullptr)
	{
		throw std::logic_error(
			"make_slice_insertion_program: No gather for the window and the "
			"element types of the operands."
		);
	}

	const auto ordinal = cuda_command_queue::cast(queue).get_ordinal();
	std::vector<std::shared_ptr<const device_table>> tables;
	// A table made here would die with the program, after every eager call,
	// and its destructor waits for the kernels that read it.
	tables.push_back(
		find_device_table(cache, ordinal, make_span(build.offsets))
	);
	const auto window_arguments =
		make_window(window, real_type, ordinal, cache, tables);

	const auto real_size = static_cast<std::int64_t>(get_size(real_type));
	const auto geometry_size = static_cast<std::int64_t>(
		slice_insertion_gather_launchers::get_geometry_size(real_type)
	);
	const auto slice_count = build.operands.slice_count;
	std::int64_t run_size = 0;
	if (slice_count != 0 && build.kept_count != 0)
	{
		const auto pair_size = build.kept_count * get_entry_size(
			build.operands.slice_extent,
			real_size,
			geometry_size
		);
		const auto budget = static_cast<std::int64_t>(
			REXLIB_CUDA_SLICE_INSERTION_SCRATCH_BYTES
		);
		run_size = std::min(
			slice_count,
			std::max(std::int64_t(1), budget / pair_size)
		);
	}

	return std::make_shared<slice_insertion_program>(
		build.operands,
		window_arguments,
		std::move(parameters),
		prepare,
		gather,
		std::move(tables),
		build.kept_count,
		run_size,
		static_cast<std::size_t>(real_size),
		static_cast<std::size_t>(geometry_size)
	);
}

} // namespace cuda
} // namespace rexlib
