// SPDX-License-Identifier: GPL-3.0-only

#include "scan_program.hpp"

#include "../reduction/reduction_plan.hpp"

#include "../../config.hpp"
#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace rexlib
{
namespace cuda
{

scan_program::scan_program(scan_plan plan, const scan_launcher &launcher)
	: m_plan(std::move(plan))
	, m_launcher(launcher)
{
	const auto size =
		m_plan.get_scratch_slot_count() *
		m_launcher.reduction.accumulator_size;
	if (size != 0)
	{
		m_scratch_requirements.emplace_back(
			size,
			std::max<std::size_t>(
				m_launcher.reduction.accumulator_alignment,
				REXLIB_CUDA_COALESCE_ALIGN_BYTES
			),
			memory_resource_affinity::device
		);
	}
}

span<const program_scratch_requirement>
scan_program::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

void scan_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	void *const output =
		cuda_buffer::cast(*output_operands[0]).get_device_ptr();
	const void *const input =
		cuda_buffer::cast(*input_operands[0]).get_device_ptr();
	void *const scratch = m_scratch_requirements.empty()
		? nullptr
		: cuda_buffer::cast(*scratch_operands[0]).get_device_ptr();

	const auto &lines = m_plan.get_lines_layout();
	const auto scans = m_plan.get_scans();
	if (scans.empty())
	{
		return;
	}

	const std::array<std::size_t, 2> input_then_output = { 1, 0 };
	const auto axis = m_plan.make_axis_layout();
	const unsigned reduction_grid_size = m_plan.has_chunk_reduction()
		? make_reduction_grid_size(
			m_plan.get_chunk_reduction(),
			context.get_profile()
		)
		: 0;
	for (std::size_t launch = 0; launch < lines.get_launch_count(); ++launch)
	{
		if (m_plan.has_chunk_reduction())
		{
			m_launcher.reduction.launch(
				context.get_stream(),
				reduction_grid_size,
				m_plan.get_chunk_reduction(),
				lines.make_flat_layout(launch, input_then_output),
				axis,
				output,
				{ input },
				scratch
			);
		}

		const auto line_layout = lines.make_flat_layout<2>(launch);
		for (const auto &pass : scans)
		{
			m_launcher.scan(
				context.get_stream(),
				make_scan_grid_size(pass, context.get_profile()),
				pass,
				line_layout,
				m_plan.get_axis_strides(),
				output,
				input,
				scratch
			);
		}
	}
}

} // namespace cuda
} // namespace rexlib
