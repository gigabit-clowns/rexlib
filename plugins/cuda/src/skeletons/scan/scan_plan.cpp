// SPDX-License-Identifier: GPL-3.0-only

#include "scan_plan.hpp"

#include "../reduction/reduction_plan.hpp"

#include "../../config.hpp"
#include "../../hardware/device_profile.hpp"

#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

namespace
{

std::int64_t magnitude(std::int64_t value) noexcept
{
	return value < 0 ? -value : value;
}

std::uint64_t divide_rounding_up(
	std::uint64_t dividend,
	std::uint64_t divisor
) noexcept
{
	return (dividend + divisor - 1) / divisor;
}

std::array<std::size_t, 2> make_element_sizes(
	std::size_t output_element_size,
	std::size_t input_element_size
) noexcept
{
	return { output_element_size, input_element_size };
}

const scan_layout_plan& check_layouts(const scan_layout_plan &layouts)
{
	if (layouts.get_slab_count() != 1)
	{
		throw std::invalid_argument(
			"scan_plan: The scan must be planned line by line."
		);
	}
	if (layouts.get_axis_extent(0) != layouts.get_axis_extent(1))
	{
		throw std::invalid_argument(
			"scan_plan: The output and the input must have the same extent "
			"along the axis."
		);
	}
	return layouts;
}

/// Whether adjacent lines of the input lie closer in memory than adjacent
/// elements of a line, so that adjacent threads read adjacent elements when
/// each scans a line of its own.
bool are_lines_closer(
	const kernel_layout &lines,
	std::int64_t input_axis_stride
) noexcept
{
	if (lines.get_kernel_rank() == 0)
	{
		return false;
	}
	return magnitude(lines.get_stride(1, 0)) < magnitude(input_axis_stride);
}

scan_pass make_scan_pass(
	unsigned rows,
	const reduction_pass &chunking,
	reduction_source source,
	bool seeded
) noexcept
{
	scan_pass pass{};
	pass.rows = rows;
	pass.line_count = chunking.kept_count;
	pass.length = chunking.reduced_count;
	pass.chunk_size = chunking.chunk_size;
	pass.chunk_count = chunking.chunk_count;
	pass.source = source;
	pass.seeded = seeded;
	return pass;
}

} // anonymous namespace

scan_plan::scan_plan(
	const scan_layout_plan &layouts,
	std::size_t output_element_size,
	std::size_t input_element_size
)
	: m_lines_layout(
		check_layouts(layouts).get_batch_layout(),
		make_span(make_element_sizes(output_element_size, input_element_size))
	)
	, m_length(layouts.get_axis_extent(0))
	, m_axis_strides{
		layouts.get_axis_stride(0) *
			static_cast<std::int64_t>(output_element_size),
		layouts.get_axis_stride(1) *
			static_cast<std::int64_t>(input_element_size)
	}
	, m_has_chunk_reduction(false)
	, m_chunk_reduction()
	, m_scratch_slot_count(0)
{
	const auto line_count = m_lines_layout.get_kernel_element_count();
	if (m_lines_layout.get_launch_count() == 0 || m_length == 0)
	{
		return;
	}

	const bool lines_first = are_lines_closer(m_lines_layout, m_axis_strides[1]);
	const auto chunking = make_reduction_pass(
		line_count,
		m_length,
		reduction_source::operands,
		lines_first ? reduction_order::lanes_first : reduction_order::rows_first
	);
	const auto rows = lines_first ? 1U : chunking.rows;
	if (chunking.chunk_count == 1)
	{
		m_scans.push_back(
			make_scan_pass(rows, chunking, reduction_source::operands, false)
		);
		return;
	}

	m_has_chunk_reduction = true;
	m_chunk_reduction = chunking;
	m_chunk_reduction.sink = reduction_sink::scratch;
	m_scratch_slot_count = line_count * chunking.chunk_count;

	const auto accumulators = make_reduction_pass(
		line_count,
		chunking.chunk_count,
		reduction_source::scratch
	);
	REXLIB_ASSERT( accumulators.chunk_count == 1 );
	m_scans.push_back(
		make_scan_pass(
			accumulators.rows,
			accumulators,
			reduction_source::scratch,
			false
		)
	);
	m_scans.push_back(
		make_scan_pass(rows, chunking, reduction_source::operands, true)
	);
}

const kernel_layout& scan_plan::get_lines_layout() const noexcept
{
	return m_lines_layout;
}

flat_layout<1> scan_plan::make_axis_layout() const noexcept
{
	flat_layout<1> result;
	if (m_length > 1)
	{
		result.set_rank(1);
		result.set_extent(0, m_length);
		result.set_stride(0, 0, m_axis_strides[1]);
	}
	return result;
}

const std::array<std::int64_t, 2>& scan_plan::get_axis_strides()
	const noexcept
{
	return m_axis_strides;
}

bool scan_plan::has_chunk_reduction() const noexcept
{
	return m_has_chunk_reduction;
}

const reduction_pass& scan_plan::get_chunk_reduction() const noexcept
{
	return m_chunk_reduction;
}

span<const scan_pass> scan_plan::get_scans() const noexcept
{
	return make_span(m_scans);
}

std::uint64_t scan_plan::get_scratch_slot_count() const noexcept
{
	return m_scratch_slot_count;
}

unsigned make_scan_grid_size(
	const scan_pass &pass,
	const device_profile &profile
) noexcept
{
	const std::uint64_t lanes = REXLIB_CUDA_BLOCK_SIZE / pass.rows;
	const auto items =
		divide_rounding_up(pass.line_count, lanes) * pass.chunk_count;
	const std::uint64_t filled =
		std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;
	const std::uint64_t limit =
		std::min<std::uint64_t>(filled, profile.get_max_grid_size());

	return static_cast<unsigned>(std::min(items, limit));
}

} // namespace cuda
} // namespace rexlib
