// SPDX-License-Identifier: GPL-3.0-only

#include "slice_extraction_program.hpp"
#include "prepare_slice_volume.hpp"
#include "prepared_volumes.hpp"

#include "../../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../../hardware/device_table.hpp"
#include "../../../hardware/event.hpp"
#include "../../../hardware/launch_context.hpp"
#include "../../../logger.hpp"
#include "../../../skeletons/core_map/launch_core_maps.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <utility>
#include <vector>

#include <cuda_runtime_api.h>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The operand of the volume, among the operands of the batch.
constexpr std::size_t volume_operand = 1;

/// The textures of a prepared volume: point, then linear.
constexpr std::size_t texture_pair_size = 2 * sizeof(cudaTextureObject_t);

} // anonymous namespace

slice_extraction_program::slice_extraction_program(
	core_map_plan plan,
	launcher_type launcher,
	std::vector<std::shared_ptr<const device_table>> tables,
	std::shared_ptr<prepared_volumes> volumes,
	std::shared_ptr<const device_table> phases,
	operand_descriptor volume
)
	: m_plan(std::move(plan))
	, m_packed_layout(
		m_plan.get_batched_core_plan().get_layout().with_packed_operand(
			volume_operand,
			texture_pair_size
		)
	)
	, m_launcher(std::move(launcher))
	, m_tables(std::move(tables))
	, m_volumes(std::move(volumes))
	, m_phases(std::move(phases))
	, m_volume(std::move(volume))
	, m_output_cores()
	, m_input_cores()
{
	const auto &cores = m_plan.get_batched_core_plan();
	m_output_cores[0] = cores.get_output_core(0);
	for (std::size_t input = 0; input < m_input_cores.size(); ++input)
	{
		m_input_cores[input] = cores.get_input_core(input);
	}
}

void slice_extraction_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> /*scratch_operands*/,
	const launch_context &context
) const
{
	const auto &layout = m_plan.get_batched_core_plan().get_layout();
	if (layout.get_launch_count() == 0 || m_plan.get_walk().get_count() == 0)
	{
		// No slice: no volume is read, so none is prepared.
		return;
	}

	const std::array<void*, 1> outputs = {{
		cuda_buffer::cast(*output_operands[0]).get_device_ptr()
	}};
	const auto *volume = static_cast<const char*>(
		cuda_buffer::cast(*input_operands[0]).get_device_ptr()
	);
	const auto *transform =
		cuda_buffer::cast(*input_operands[1]).get_device_ptr();
	const auto *radial = cuda_buffer::cast(*input_operands[2]).get_device_ptr();

	const auto stream = context.get_stream();
	const auto &volume_core = m_input_cores[0];
	prepared_volumes_source source{
		m_volume,
		std::vector<std::int64_t>(layout.get_packed_count(volume_operand)),
		static_cast<std::size_t>(volume_core.get_extent(0)),
		m_volume.get_data_type()
	};
	source.volume.set_content_stamp(context.get_input_stamp(0));
	for (std::size_t index = 0; index < source.offsets.size(); ++index)
	{
		source.offsets[index] =
			layout.compute_packed_offset(volume_operand, index);
	}
	const auto *phases = m_phases != nullptr
		? static_cast<const double*>(m_phases->get_data())
		: nullptr;

	// The fill reads the phases, also when it fails before the core map.
	auto phase_use = m_phases != nullptr ? m_phases->reserve_use() : nullptr;
	const auto record_phase_use = [this, &phase_use, stream]
	{
		if (phase_use != nullptr)
		{
			m_phases->record_use(stream, std::move(phase_use));
		}
	};

	try
	{
		m_volumes->read(
			source,
			stream,
			[&context, &source, &volume_core, stream, volume, phases] (
				std::size_t index,
				cudaSurfaceObject_t surface
			)
			{
				prepare_slice_volume(
					stream,
					context.get_profile(),
					surface,
					volume + source.offsets[index],
					volume_core,
					source.type,
					phases
				);
			},
			[this, &outputs, &context, transform, radial] (
				const cudaTextureObject_t *textures
			)
			{
				const std::array<const void*, 3> inputs = {{
					textures,
					transform,
					radial
				}};
				launch_core_maps<1, 3>(
					m_plan,
					m_packed_layout,
					m_launcher,
					make_span(m_tables),
					outputs,
					inputs,
					m_output_cores,
					m_input_cores,
					context
				);
			}
		);
	}
	catch (...)
	{
		try
		{
			record_phase_use();
		}
		catch (const std::exception &exception)
		{
			REXLIB_CUDA_LOG_ERROR(
				"slice_extraction_program::launch: The reads of a failed "
				"fill could not be recorded: {}",
				exception.what()
			);
		}
		throw;
	}
	record_phase_use();
}

} // namespace cuda
} // namespace rexlib
