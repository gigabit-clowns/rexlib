// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief What the kernels of a slice matching share: where a hypothesis
 * finds its operands and its scratch.
 *
 * Device code: only a file that nvcc compiles includes it.
 */

#include "slice_matching_launchers.hpp"

#include "../../../hardware/device_profile.hpp"
#include "../../../hardware/error.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{
namespace matching
{

/// The threads of a block that takes an element a thread.
constexpr std::int32_t element_block_size = 256;

/// The row of the table of an element of a group.
__device__ inline const std::int64_t* get_row(
	const slice_matching_operands &operands,
	slice_matching_group group,
	std::int64_t element
) noexcept
{
	return operands.offsets +
		operands.starts[static_cast<int>(group)] +
		element * static_cast<std::int64_t>(slice_matching_column_count);
}

/// The value of a column of a row of the table.
__device__ inline std::int64_t at(
	const std::int64_t *row,
	slice_matching_column column
) noexcept
{
	return row[static_cast<int>(column)];
}

/// The elements of a group.
__device__ inline std::int64_t count_of(
	const slice_matching_operands &operands,
	slice_matching_group group
) noexcept
{
	return operands.counts[static_cast<int>(group)];
}

/// The reduced elements of a group per kept one.
__device__ inline std::int64_t reduced_count_of(
	const slice_matching_operands &operands,
	slice_matching_group group
) noexcept
{
	return operands.reduced_counts[static_cast<int>(group)];
}

/// The first image of a row group, or the count of images for the count of
/// row groups.
__device__ inline std::int64_t get_first_image(
	const slice_matching_operands &operands,
	std::int64_t row_group
) noexcept
{
	return row_group / operands.span_row_groups * operands.image_span +
		row_group % operands.span_row_groups * operands.row_group_images;
}

/// The images of a row group.
__device__ inline std::int32_t get_image_count(
	const slice_matching_operands &operands,
	std::int64_t row_group
) noexcept
{
	const auto left = operands.image_span -
		row_group % operands.span_row_groups * operands.row_group_images;
	return static_cast<std::int32_t>(
		left < operands.row_group_images ? left : operands.row_group_images
	);
}

/// The slot of a slice in the arrays of a run.
__device__ inline std::int64_t get_slice_slot(
	const slice_matching_device_run &run,
	std::int64_t pairing_slot,
	std::int64_t column_slot
) noexcept
{
	return pairing_slot * run.column_count + column_slot;
}

/// The slot of an image in the arrays of a run.
__device__ inline std::int64_t get_image_slot(
	const slice_matching_device_run &run,
	std::int64_t pairing_slot,
	std::int64_t image_slot
) noexcept
{
	return pairing_slot * run.image_count + image_slot;
}

/// Whether a score to add to stands for a hypothesis that is not scored.
template <typename T>
__device__ inline bool is_skipped(T prior) noexcept
{
	return prior == -std::numeric_limits<T>::infinity();
}

/**
 * @brief Tell whether an element of the output is scored: the kept
 * positions of an element of each group.
 *
 * The scores to add to step along kept axes alone, so any reduced element
 * of each kept one reads the same.
 */
template <typename T>
__device__ inline bool is_live(
	const slice_matching_operands &operands,
	const std::int64_t *pairing_row,
	const std::int64_t *column_row,
	const std::int64_t *image_row,
	const std::int64_t *shift_row
) noexcept
{
	const auto column = slice_matching_column::prior;
	const auto *prior = operands.prior +
		at(pairing_row, column) + at(column_row, column) +
		at(image_row, column) + at(shift_row, column);
	return !is_skipped(*reinterpret_cast<const T*>(prior));
}

/**
 * @brief Tell whether an image has a live hypothesis with a slice: over
 * its kept shifts.
 */
template <typename T>
__device__ inline bool has_live_shift(
	const slice_matching_operands &operands,
	const std::int64_t *pairing_row,
	const std::int64_t *column_row,
	const std::int64_t *image_row
) noexcept
{
	const auto shift_count = count_of(operands, slice_matching_group::shifts);
	const auto step = reduced_count_of(operands, slice_matching_group::shifts);
	for (std::int64_t shift = 0; shift < shift_count; shift += step)
	{
		const auto *shift_row =
			get_row(operands, slice_matching_group::shifts, shift);
		if (
			is_live<T>(operands, pairing_row, column_row, image_row, shift_row)
		)
		{
			return true;
		}
	}
	return false;
}

/// The samples of an image up to its last shell.
__device__ inline std::int32_t get_sample_end(
	const slice_matching_operands &operands,
	std::int32_t last_shell
) noexcept
{
	return last_shell < 0 ? 0 : operands.shell_ends[last_shell];
}

/// The parts that hold samples up to an end.
__device__ inline std::int32_t get_part_end(
	const slice_matching_operands &operands,
	std::int32_t sample_end
) noexcept
{
	return (sample_end + operands.part_samples - 1) / operands.part_samples;
}

/// A count of samples rounded up to whole strides.
__device__ inline std::int32_t round_up_to_stride(
	std::int32_t samples,
	std::int32_t stride
) noexcept
{
	return (samples + stride - 1) / stride * stride;
}

/**
 * @brief The blocks of element_block_size threads that take a count of
 * elements, a thread each.
 *
 * @throws std::invalid_argument If the device takes fewer blocks in a
 * grid.
 */
inline unsigned count_element_blocks(
	const device_profile &profile,
	std::int64_t count
)
{
	const auto blocks = (count + element_block_size - 1) / element_block_size;
	if (blocks > static_cast<std::int64_t>(profile.get_max_grid_size()))
	{
		throw std::invalid_argument(
			"slice matching: A run needs more blocks than the device takes "
			"in a grid."
		);
	}
	return static_cast<unsigned>(blocks);
}

/// The element of a thread of a grid of element blocks.
__device__ inline std::int64_t get_thread_element() noexcept
{
	return static_cast<std::int64_t>(blockIdx.x) * element_block_size +
		threadIdx.x;
}

} // namespace matching
} // namespace cuda
} // namespace rexlib
