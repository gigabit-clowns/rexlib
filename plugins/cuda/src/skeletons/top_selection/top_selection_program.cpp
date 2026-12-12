// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_program.hpp"

#include "../../config.hpp"
#include "../../hardware/caching_allocator/cuda_buffer.hpp"
#include "../../hardware/launch_context.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

constexpr std::size_t no_operand = static_cast<std::size_t>(-1);

void* locate_scratch(
	span<const std::shared_ptr<buffer>> scratch_operands,
	std::size_t operand
)
{
	return operand == no_operand
		? nullptr
		: cuda_buffer::cast(*scratch_operands[operand]).get_device_ptr();
}

} // anonymous namespace

top_selection_program::top_selection_program(
	top_selection_plan plan,
	const top_selection_launcher &launcher
)
	: m_plan(std::move(plan))
	, m_launcher(launcher)
	, m_sort_storage_bytes(0)
	, m_scratch_operands{ no_operand, no_operand, no_operand, no_operand }
{
	const auto value_size = m_plan.get_value_size();
	if (m_plan.get_regime() == top_selection_regime::sort)
	{
		const auto entry_count = m_plan.get_sort_entry_count();
		if (entry_count == 0)
		{
			return;
		}
		m_sort_storage_bytes = m_launcher.size_sort_storage(entry_count);
		m_scratch_operands[0] = add_scratch(
			entry_count * make_top_selection_sort_entry_size(value_size),
			sizeof(std::int64_t)
		);
		if (m_sort_storage_bytes != 0)
		{
			m_scratch_operands[1] = add_scratch(m_sort_storage_bytes, 1);
		}
		return;
	}

	for (unsigned buffer = 0; buffer < 2; ++buffer)
	{
		const auto slots = m_plan.get_run_slot_count(buffer);
		if (slots == 0)
		{
			continue;
		}
		const auto first = std::size_t(2) * buffer;
		m_scratch_operands[first] = add_scratch(slots * value_size, value_size);
		m_scratch_operands[first + 1] =
			add_scratch(slots * sizeof(std::int64_t), sizeof(std::int64_t));
	}
}

span<const program_scratch_requirement>
top_selection_program::get_scratch_requirements() const
{
	return make_span(m_scratch_requirements);
}

void top_selection_program::launch(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands,
	const launch_context &context
) const
{
	const auto memory =
		locate_memory(output_operands, input_operands, scratch_operands);
	const auto &lines = m_plan.get_lines_layout();
	const auto &profile = context.get_profile();
	const auto passes = m_plan.get_passes();
	const auto group_line_count = m_plan.get_sort_group_line_count();
	if (passes.empty() && group_line_count == 0)
	{
		return;
	}

	for (std::size_t launch = 0; launch < lines.get_launch_count(); ++launch)
	{
		const auto line_layout = lines.make_flat_layout<3>(launch);
		for (const auto &pass : passes)
		{
			const bool by_threads =
				pass.regime == top_selection_regime::thread;
			m_launcher.select(
				context.get_stream(),
				make_top_selection_grid_size(
					pass.line_count * pass.partition_count,
					by_threads ? REXLIB_CUDA_BLOCK_SIZE : 1,
					profile
				),
				pass,
				line_layout,
				m_plan.get_axis_strides(),
				memory
			);
		}

		if (group_line_count == 0)
		{
			continue;
		}
		const auto line_count = lines.get_kernel_element_count();
		for (std::uint64_t first = 0; first < line_count;
			first += group_line_count)
		{
			top_selection_sort_pass pass{};
			pass.first_line = first;
			pass.line_count = std::min(group_line_count, line_count - first);
			pass.length = m_plan.get_length();
			pass.kept = m_plan.get_kept();
			pass.sort_storage_bytes = m_sort_storage_bytes;
			pass.stage_grid_size = make_top_selection_grid_size(
				pass.line_count * pass.length,
				REXLIB_CUDA_BLOCK_SIZE,
				profile
			);
			pass.gather_grid_size = make_top_selection_grid_size(
				pass.line_count * pass.kept,
				REXLIB_CUDA_BLOCK_SIZE,
				profile
			);
			m_launcher.sort(
				context.get_stream(),
				pass,
				line_layout,
				m_plan.get_axis_strides(),
				memory
			);
		}
	}
}

std::size_t top_selection_program::add_scratch(
	std::size_t size,
	std::size_t alignment
)
{
	m_scratch_requirements.emplace_back(
		size,
		std::max<std::size_t>(alignment, REXLIB_CUDA_COALESCE_ALIGN_BYTES),
		memory_resource_affinity::device
	);
	return m_scratch_requirements.size() - 1;
}

top_selection_memory top_selection_program::locate_memory(
	span<const std::shared_ptr<buffer>> output_operands,
	span<const std::shared_ptr<const buffer>> input_operands,
	span<const std::shared_ptr<buffer>> scratch_operands
) const
{
	top_selection_memory memory{};
	memory.values = cuda_buffer::cast(*output_operands[0]).get_device_ptr();
	memory.indices = cuda_buffer::cast(*output_operands[1]).get_device_ptr();
	memory.source = cuda_buffer::cast(*input_operands[0]).get_device_ptr();
	if (m_plan.get_regime() == top_selection_regime::sort)
	{
		memory.sort_entries =
			locate_scratch(scratch_operands, m_scratch_operands[0]);
		memory.sort_storage =
			locate_scratch(scratch_operands, m_scratch_operands[1]);
		return memory;
	}

	for (unsigned buffer = 0; buffer < 2; ++buffer)
	{
		const auto first = std::size_t(2) * buffer;
		memory.run_values[buffer] =
			locate_scratch(scratch_operands, m_scratch_operands[first]);
		memory.run_positions[buffer] = static_cast<std::int64_t*>(
			locate_scratch(scratch_operands, m_scratch_operands[first + 1])
		);
	}
	return memory;
}

} // namespace cuda
} // namespace rexlib
