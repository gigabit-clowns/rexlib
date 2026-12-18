// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_program.hpp"
#include "prepare_slice_volume.hpp"

#include "../../../config.hpp"
#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/device_table.hpp"
#include "../../../hardware/error.hpp"
#include "../../../hardware/event.hpp"
#include "../../../hardware/launch_context.hpp"
#include "../../../logger.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <cstdint>
#include <exception>
#include <utility>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The alignment of each array of the scratch, which the widest element a
/// kernel loads from one divides.
constexpr std::size_t array_alignment = 256;

std::size_t round_up(std::size_t size) noexcept
{
	return (size + array_alignment - 1) / array_alignment * array_alignment;
}

const char* get_input(
	span<const std::shared_ptr<const buffer>> operands,
	std::size_t input
)
{
	return input == slice_matching_inputs::none
		? nullptr
		: static_cast<const char*>(
			cuda_buffer::cast(*operands[input]).get_device_ptr()
		);
}

} // anonymous namespace

slice_matching_program::slice_matching_program(
	const slice_matching_operands &operands,
	const slice_matching_inputs &inputs,
	std::vector<slice_matching_program_run> runs,
	const slice_matching_scratch_sizes &scratch,
	const slice_matching_program_launchers &launchers,
	const slice_window_arguments &window,
	std::vector<unsigned char> parameters,
	slice_matching_tables tables,
	slice_matching_volumes volumes
)
	: m_operands(operands)
	, m_inputs(inputs)
	, m_runs(std::move(runs))
	, m_launchers(launchers)
	, m_window(window)
	, m_parameters(std::move(parameters))
	, m_tables(std::move(tables))
	, m_volumes(std::move(volumes))
	, m_scratch_offsets{}
	, m_sums_size(scratch.sums)
{
	// In the order of the arrays of slice_matching_device_run.
	const std::array<std::size_t, scratch_array_count> sizes = {{
		scratch.used,
		scratch.slice_states,
		scratch.slices,
		scratch.row_states,
		scratch.row_samples,
		scratch.row_weights,
		scratch.row_ends,
		scratch.phases,
		scratch.live,
		scratch.flags,
		scratch.lists,
		scratch.counts,
		scratch.power_parts,
		scratch.cross_parts,
		scratch.column_sums,
		scratch.marks,
		scratch.mark_sums,
		scratch.terms,
		scratch.unit_shells,
		scratch.last_shells,
		scratch.sums
	}};
	std::size_t size = 0;
	for (std::size_t array = 0; array < sizes.size(); ++array)
	{
		m_scratch_offsets[array] = size;
		// A program without runs reads only its sums.
		size += m_runs.empty() && array + 1 != sizes.size()
			? 0
			: round_up(sizes[array]);
	}
	if (size != 0)
	{
		m_scratch_requirements.emplace_back(
			size,
			REXLIB_CUDA_COALESCE_ALIGN_BYTES,
			memory_resource_affinity::device
		);
	}
}

span<const program_scratch_requirement>
slice_matching_program::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

void slice_matching_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	if (m_runs.empty() && m_operands.accumulates == 0)
	{
		// No output to give.
		return;
	}

	auto operands = m_operands;
	operands.mark = get_input(input_operands, m_inputs.mark);
	for (std::size_t output = 0; output < output_operands.size(); ++output)
	{
		operands.accumulators[output] =
			get_input(input_operands, m_inputs.accumulators[output]);
		operands.outputs[output] = static_cast<char*>(
			cuda_buffer::cast(*output_operands[output]).get_device_ptr()
		);
	}
	operands.image = get_input(input_operands, m_inputs.image);
	operands.transfer = get_input(input_operands, m_inputs.transfer);
	operands.radial = get_input(input_operands, m_inputs.radial);
	operands.shift = get_input(input_operands, m_inputs.shift);
	operands.transform = get_input(input_operands, m_inputs.transform);
	operands.offsets =
		static_cast<const std::int64_t*>(m_tables.offsets->get_data());
	if (!m_runs.empty())
	{
		operands.radial_offsets = static_cast<const std::int64_t*>(
			m_tables.radial_offsets->get_data()
		);
		operands.samples =
			static_cast<const slice_sample*>(m_tables.samples->get_data());
		operands.shell_ends = static_cast<const std::int32_t*>(
			m_tables.shell_ends->get_data()
		);
	}
	char *scratch = m_scratch_requirements.empty()
		? nullptr
		: static_cast<char*>(
			cuda_buffer::cast(*scratch_operands[0]).get_device_ptr()
		);

	const auto tables = list_tables();
	std::array<std::unique_ptr<event>, 6> uses;
	for (std::size_t i = 0; i < tables.size(); ++i)
	{
		if (tables[i] != nullptr)
		{
			uses[i] = tables[i]->reserve_use();
		}
	}
	const auto stream = context.get_stream();
	const auto record_uses = [&tables, &uses, stream]
	{
		for (std::size_t i = 0; i < tables.size(); ++i)
		{
			if (tables[i] != nullptr)
			{
				tables[i]->record_use(stream, std::move(uses[i]));
			}
		}
	};

	try
	{
		if (m_runs.empty())
		{
			// No slice: no volume is read, so none is prepared.
			issue(operands, scratch, context);
		}
		else
		{
			auto source = m_volumes.source;
			source.volume.set_content_stamp(
				context.get_input_stamp(m_inputs.volume)
			);
			const auto *volume = get_input(input_operands, m_inputs.volume);
			const auto *phases = m_tables.volume_phases != nullptr
				? static_cast<const double*>(
					m_tables.volume_phases->get_data()
				)
				: nullptr;
			m_volumes.prepared->read(
				source,
				stream,
				[this, &context, &source, stream, volume, phases] (
					std::size_t index,
					cudaSurfaceObject_t surface
				)
				{
					prepare_slice_volume(
						stream,
						context.get_profile(),
						surface,
						volume + source.offsets[index],
						m_volumes.core,
						source.type,
						phases
					);
				},
				[this, &operands, &context, scratch] (
					const cudaTextureObject_t *textures
				)
				{
					operands.textures = textures;
					issue(operands, scratch, context);
				}
			);
		}
	}
	catch (...)
	{
		// The launches issued before the failure read the tables too.
		try
		{
			record_uses();
		}
		catch (const std::exception &exception)
		{
			REXLIB_CUDA_LOG_ERROR(
				"slice_matching_program: The reads of a failed launch could "
				"not be recorded: {}",
				exception.what()
			);
		}
		throw;
	}
	record_uses();
}

std::array<const device_table*, 6>
slice_matching_program::list_tables() const noexcept
{
	return {{
		m_tables.offsets.get(),
		m_tables.radial_offsets.get(),
		m_tables.samples.get(),
		m_tables.shell_ends.get(),
		m_tables.window.get(),
		m_tables.volume_phases.get()
	}};
}

slice_matching_device_run slice_matching_program::place(
	const slice_matching_device_run &ranges,
	char *scratch
) const noexcept
{
	std::size_t array = 0;
	const auto next = [this, scratch, &array] () -> void*
	{
		return scratch + m_scratch_offsets[array++];
	};
	auto run = ranges;
	run.used = static_cast<std::uint8_t*>(next());
	run.slice_states = static_cast<char*>(next());
	run.slices = static_cast<char*>(next());
	run.row_states = static_cast<char*>(next());
	run.row_samples = static_cast<char*>(next());
	run.row_weights = static_cast<char*>(next());
	run.row_ends = static_cast<std::int32_t*>(next());
	run.phases = static_cast<char*>(next());
	run.live = static_cast<std::uint8_t*>(next());
	run.flags = static_cast<std::uint8_t*>(next());
	run.lists = static_cast<std::int32_t*>(next());
	run.counts = static_cast<std::int32_t*>(next());
	run.power_parts = static_cast<char*>(next());
	run.cross_parts = static_cast<char*>(next());
	run.column_sums = static_cast<double*>(next());
	run.marks = static_cast<char*>(next());
	run.mark_sums = static_cast<double*>(next());
	run.terms = static_cast<double*>(next());
	run.unit_shells = static_cast<double*>(next());
	run.last_shells = static_cast<std::int32_t*>(next());
	run.sums = static_cast<double*>(next());
	return run;
}

void slice_matching_program::issue(
	const slice_matching_operands &operands,
	char *scratch,
	const launch_context &context
) const
{
	const auto stream = context.get_stream();
	const auto &profile = context.get_profile();
	const auto &stages = *m_launchers.stages;
	const auto &statistic = *m_launchers.statistic;
	const auto whole = place(slice_matching_device_run{}, scratch);

	if (operands.accumulates != 0)
	{
		REXLIB_CUDA_CHECK(
			cudaMemsetAsync(whole.sums, 0, m_sums_size, stream)
		);
	}
	if (!m_runs.empty())
	{
		stages.shells(stream, profile, operands, whole);
		if (operands.row_phases == 0)
		{
			// The tables of the shifts are those of every run.
			stages.phases(stream, profile, operands, whole);
		}
	}

	for (const auto &planned : m_runs)
	{
		const auto run = place(planned.ranges, scratch);
		if (planned.extracts)
		{
			stages.uses(stream, profile, operands, run);
			m_launchers.extract(stream, profile, operands, run, m_window);
		}
		if (operands.row_phases != 0)
		{
			stages.phases(stream, profile, operands, run);
		}
		m_launchers.rows(stream, profile, operands, run, m_parameters.data());
		statistic.run(stream, profile, operands, run);
	}

	if (operands.accumulates != 0)
	{
		statistic.finish(stream, profile, operands, whole);
	}
}

} // namespace cuda
} // namespace rexlib
