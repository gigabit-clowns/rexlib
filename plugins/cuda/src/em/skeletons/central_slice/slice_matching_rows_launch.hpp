// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief The row side of a slice matching, for the launch table of each
 * matching to instantiate with its transfer.
 *
 * Only a CUDA source includes this file.
 */

#include "slice_matching_device.hpp"
#include "slice_matching_launchers.hpp"

#include <cstdint>
#include <stdexcept>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace detail
{

/// Where an image of a run keeps the state of its transfer.
template <typename T, typename Transfer>
__device__ inline typename Transfer::template image_state<T> *
get_row_state(const slice_matching_device_run &run, std::int64_t slot) noexcept
{
	using state_type = typename Transfer::template image_state<T>;
	static_assert(
		sizeof(state_type) <= slice_matching_layout::row_state_bytes,
		"The scratch of an image should hold the state of its transfer."
	);
	return reinterpret_cast<state_type*>(
		run.row_states + slot * slice_matching_layout::row_state_bytes
	);
}

/**
 * @brief Make the state of the transfer of each image of a run, a thread
 * per image.
 *
 * It is a stage of its own since a thread for each sample would spend more
 * on it than on its sample: the state of a CTF takes a sine and a cosine
 * in double precision.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. Its image_state is made from
 * the parameters of the operation and those of the image, gives c at a
 * frequency and takes at most slice_matching_layout::row_state_bytes.
 */
template <typename T, typename Transfer>
__global__ void __launch_bounds__(matching::element_block_size)
slice_matching_row_states_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run,
	const typename Transfer::parameters_type parameters
)
{
	using namespace matching;

	const auto slot = get_thread_element();
	if (slot >= run.pairing_count * run.image_count)
	{
		return;
	}

	const auto *pairing_row = get_row(
		operands,
		slice_matching_group::pairing,
		run.first_pairing + slot / run.image_count
	);
	const auto *image_row = get_row(
		operands,
		slice_matching_group::images,
		run.first_image + slot % run.image_count
	);
	*get_row_state<T, Transfer>(run, slot) =
		typename Transfer::template image_state<T>(
			parameters,
			operands.transfer +
				at(pairing_row, slice_matching_column::transfer) +
				at(image_row, slice_matching_column::transfer),
			operands.transfer_core
		);
}

/**
 * @brief Prepare an image of a run for the product and the power, a thread
 * per sample: Q = m r c X and the weight m r c^2 of |S|^2, with m the
 * multiplicity of the sample, r its radial weight, c the transfer of the
 * image and X its element.
 *
 * Past the last shell of the image with a radial weight other than 0 both
 * are 0 and the image is not read. The first thread writes how many
 * samples the image reads.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image, whose state
 * slice_matching_row_states_kernel has made.
 */
template <typename T, typename Transfer>
__global__ void __launch_bounds__(matching::element_block_size)
slice_matching_rows_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	using namespace matching;

	const auto slot = static_cast<std::int64_t>(blockIdx.x);
	const auto k = static_cast<std::int32_t>(
		blockIdx.y * element_block_size + threadIdx.x
	);
	if (k >= operands.padded_sample_count)
	{
		return;
	}

	const auto *pairing_row = get_row(
		operands,
		slice_matching_group::pairing,
		run.first_pairing + slot / run.image_count
	);
	const auto *image_row = get_row(
		operands,
		slice_matching_group::images,
		run.first_image + slot % run.image_count
	);
	const auto offset = [&] (slice_matching_column column)
	{
		return at(pairing_row, column) + at(image_row, column);
	};
	const auto end = get_sample_end(
		operands,
		run.last_shells[offset(slice_matching_column::radial_index)]
	);
	if (k == 0)
	{
		run.row_ends[slot] = end;
	}

	T real(0);
	T imaginary(0);
	T weight(0);
	if (k < end)
	{
		const auto sample = operands.samples[k];
		const auto radial = *reinterpret_cast<const T*>(
			operands.radial + offset(slice_matching_column::radial) +
			sample.shell * operands.radial_core.get_stride(0)
		);
		const T value =
			(*get_row_state<T, Transfer>(run, slot))(sample.k_x, sample.k_y);
		const T scaled = (static_cast<T>(sample.multiplicity) * radial) * value;

		const auto n = operands.slice_extent;
		const auto row = sample.k_y < 0 ? sample.k_y + n : sample.k_y;
		const auto *element = reinterpret_cast<const T*>(
			operands.image + offset(slice_matching_column::image) +
			row * operands.image_core.get_stride(0) +
			sample.k_x * operands.image_core.get_stride(1)
		);
		real = scaled * element[0];
		imaginary = scaled * element[1];
		weight = scaled * value;
	}

	const auto at_sample = slot * operands.padded_sample_count + k;
	auto *samples = reinterpret_cast<T*>(run.row_samples) + 2 * at_sample;
	samples[0] = real;
	samples[1] = imaginary;
	reinterpret_cast<T*>(run.row_weights)[at_sample] = weight;
}

} // namespace detail

/**
 * @brief Launch the row side of a run, for a real type and a transfer.
 */
template <typename T, typename Transfer>
void launch_slice_matching_rows(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	const void *parameters
)
{
	const auto slot_count = run.pairing_count * run.image_count;
	const auto sample_blocks =
		(operands.padded_sample_count + matching::element_block_size - 1) /
		matching::element_block_size;
	if (
		slot_count > static_cast<std::int64_t>(profile.get_max_grid_size()) ||
		sample_blocks > slice_matching_layout::max_grid_extent
	)
	{
		throw std::invalid_argument(
			"launch_slice_matching_rows: The run needs more blocks than the "
			"device takes in a grid."
		);
	}
	detail::slice_matching_row_states_kernel<T, Transfer>
		<<<
			matching::count_element_blocks(profile, slot_count),
			matching::element_block_size,
			0,
			stream
		>>>(
			operands,
			run,
			*static_cast<const typename Transfer::parameters_type*>(parameters)
		);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	detail::slice_matching_rows_kernel<T, Transfer>
		<<<
			dim3(
				static_cast<unsigned>(slot_count),
				static_cast<unsigned>(sample_blocks)
			),
			matching::element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
