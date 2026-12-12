// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_plan.hpp"

#include "../../config.hpp"
#include "../../hardware/device_profile.hpp"

#include <rexlib/core/dispatch/scan_layout_plan.hpp>

#include <algorithm>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

static_assert(
	REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY % REXLIB_CUDA_BLOCK_SIZE == 0,
	"The entries of a block must be a multiple of its threads."
);
static_assert(
	REXLIB_CUDA_TOP_SELECTION_MAX_KEPT + REXLIB_CUDA_BLOCK_SIZE <=
		REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY,
	"A block must hold the elements it keeps and one element per thread."
);
static_assert(
	REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO >= 2,
	"Each pass over the runs of a line must cut them."
);

std::uint64_t divide_rounding_up(
	std::uint64_t dividend,
	std::uint64_t divisor
) noexcept
{
	return (dividend + divisor - 1) / divisor;
}

const scan_layout_plan& check_layouts(const scan_layout_plan &layouts)
{
	if (layouts.get_slab_count() != 1)
	{
		throw std::invalid_argument(
			"top_selection_plan: The selection must be planned line by line."
		);
	}
	if (layouts.get_axis_extent(0) != layouts.get_axis_extent(1))
	{
		throw std::invalid_argument(
			"top_selection_plan: The values and the indices must have the "
			"same extent along the axis."
		);
	}
	if (layouts.get_axis_extent(0) > layouts.get_axis_extent(2))
	{
		throw std::invalid_argument(
			"top_selection_plan: The values must not have more elements "
			"along the axis than the source."
		);
	}
	return layouts;
}

std::array<std::size_t, 3> make_element_sizes(std::size_t value_size) noexcept
{
	return { value_size, sizeof(std::int64_t), value_size };
}

top_selection_regime choose_regime(
	std::uint64_t length,
	std::uint64_t kept
) noexcept
{
	if (length <= REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH)
	{
		return top_selection_regime::warp;
	}
	if (kept <= REXLIB_CUDA_TOP_SELECTION_MAX_KEPT)
	{
		return top_selection_regime::block;
	}
	return top_selection_regime::sort;
}

/// The partitions of each line of a pass by blocks: as many as the budget
/// allows, each holding enough candidates.
std::uint64_t count_partitions(
	std::uint64_t budget,
	std::uint64_t line_count,
	std::uint64_t length,
	std::uint64_t kept
) noexcept
{
	const std::uint64_t minimum_size = std::max<std::uint64_t>(
		REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION,
		std::uint64_t(REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO) * kept
	);
	const auto by_size = length / minimum_size;
	const auto by_budget = std::max<std::uint64_t>(budget / line_count, 1);
	return std::max<std::uint64_t>(std::min(by_size, by_budget), 1);
}

} // anonymous namespace

top_selection_plan::top_selection_plan(
	const scan_layout_plan &layouts,
	std::size_t value_size,
	std::uint64_t partition_budget
)
	: m_lines_layout(
		check_layouts(layouts).get_batch_layout(),
		make_span(make_element_sizes(value_size))
	)
	, m_axis_strides{
		layouts.get_axis_stride(0) * static_cast<std::int64_t>(value_size),
		layouts.get_axis_stride(1) *
			static_cast<std::int64_t>(sizeof(std::int64_t)),
		layouts.get_axis_stride(2) * static_cast<std::int64_t>(value_size)
	}
	, m_value_size(value_size)
	, m_partition_budget(std::max<std::uint64_t>(partition_budget, 1))
	, m_length(layouts.get_axis_extent(2))
	, m_kept(layouts.get_axis_extent(0))
	, m_regime(choose_regime(m_length, m_kept))
	, m_run_slot_counts{ 0, 0 }
	, m_sort_group_line_count(0)
{
	if (m_lines_layout.get_launch_count() == 0 || m_kept == 0)
	{
		return;
	}

	switch (m_regime)
	{
	case top_selection_regime::warp:
	{
		top_selection_pass pass{};
		pass.regime = top_selection_regime::warp;
		pass.line_count = m_lines_layout.get_kernel_element_count();
		pass.length = m_length;
		pass.kept = m_kept;
		pass.partition_count = 1;
		pass.source = reduction_source::operands;
		pass.sink = reduction_sink::outputs;
		m_passes.push_back(pass);
		break;
	}
	case top_selection_regime::block:
		plan_block_passes();
		break;
	case top_selection_regime::sort:
		plan_sort_groups(value_size);
		break;
	}
}

const kernel_layout& top_selection_plan::get_lines_layout() const noexcept
{
	return m_lines_layout;
}

const std::array<std::int64_t, 3>& top_selection_plan::get_axis_strides()
	const noexcept
{
	return m_axis_strides;
}

top_selection_regime top_selection_plan::get_regime() const noexcept
{
	return m_regime;
}

span<const top_selection_pass> top_selection_plan::get_passes()
	const noexcept
{
	return make_span(m_passes);
}

std::uint64_t top_selection_plan::get_run_slot_count(
	unsigned buffer
) const noexcept
{
	return m_run_slot_counts[buffer];
}

std::uint64_t top_selection_plan::get_sort_group_line_count() const noexcept
{
	return m_sort_group_line_count;
}

std::uint64_t top_selection_plan::get_sort_entry_count() const noexcept
{
	return m_sort_group_line_count * m_length;
}

std::size_t top_selection_plan::get_value_size() const noexcept
{
	return m_value_size;
}

std::uint64_t top_selection_plan::get_length() const noexcept
{
	return m_length;
}

std::uint64_t top_selection_plan::get_kept() const noexcept
{
	return m_kept;
}

void top_selection_plan::plan_block_passes()
{
	const auto line_count = m_lines_layout.get_kernel_element_count();
	auto length = m_length;
	auto source = reduction_source::operands;
	unsigned read_buffer = 0;
	unsigned write_buffer = 0;
	for (;;)
	{
		const auto partition_count =
			count_partitions(m_partition_budget, line_count, length, m_kept);

		top_selection_pass pass{};
		pass.regime = top_selection_regime::block;
		pass.line_count = line_count;
		pass.length = length;
		pass.kept = m_kept;
		pass.partition_count = partition_count;
		pass.source = source;
		pass.sink = partition_count == 1
			? reduction_sink::outputs
			: reduction_sink::scratch;
		pass.read_buffer = read_buffer;
		pass.write_buffer = write_buffer;
		m_passes.push_back(pass);
		if (partition_count == 1)
		{
			break;
		}

		const auto slots = line_count * partition_count * m_kept;
		m_run_slot_counts[write_buffer] =
			std::max(m_run_slot_counts[write_buffer], slots);
		length = partition_count * m_kept;
		source = reduction_source::scratch;
		read_buffer = write_buffer;
		write_buffer = 1 - write_buffer;
	}
}

void top_selection_plan::plan_sort_groups(std::size_t value_size)
{
	const auto line_count = m_lines_layout.get_kernel_element_count();
	const auto line_bytes =
		2 * m_length * make_top_selection_sort_entry_size(value_size);
	const auto group = std::max<std::uint64_t>(
		REXLIB_CUDA_TOP_SELECTION_MAX_SORT_BYTES / line_bytes,
		1
	);
	m_sort_group_line_count = std::min(group, line_count);
}

std::uint64_t make_top_selection_partition_budget(
	const device_profile &profile
) noexcept
{
	return std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR;
}

unsigned make_top_selection_grid_size(
	std::uint64_t work_items,
	std::uint64_t items_per_block,
	const device_profile &profile
) noexcept
{
	const auto blocks = divide_rounding_up(work_items, items_per_block);
	const std::uint64_t filled =
		std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;
	const std::uint64_t limit =
		std::min<std::uint64_t>(filled, profile.get_max_grid_size());

	return static_cast<unsigned>(std::min(blocks, limit));
}

} // namespace cuda
} // namespace rexlib
