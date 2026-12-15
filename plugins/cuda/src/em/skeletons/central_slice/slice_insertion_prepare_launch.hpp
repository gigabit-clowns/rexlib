// SPDX-License-Identifier: GPL-3.0-only

#pragma once

/**
 * @file
 * @brief The first stage of an insertion, for the launch table of each
 * insertion to instantiate with its sample weight.
 *
 * Only a CUDA source includes this file.
 */

#include "slice_insertion_geometry.hpp"
#include "slice_insertion_launchers.hpp"

#include "../../../hardware/device_profile.hpp"
#include "../../../hardware/error.hpp"
#include "../../../numerical/element_types.hpp"

#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/slice_shell.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line

#include <cstdint>
#include <new>
#include <stdexcept>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace detail
{

/**
 * @brief Read an element of a real input along up to two core axes.
 */
template <typename T>
__device__ inline T read_real(
	const char *base,
	const device_core &core,
	std::int64_t first,
	std::int64_t second
) noexcept
{
	return *reinterpret_cast<const T*>(
		base + first * core.get_stride(0) +
		(core.get_rank() > 1 ? second * core.get_stride(1) : 0)
	);
}

/**
 * @brief The offsets, in bytes, of every input at an element of a group.
 */
__device__ inline const std::int64_t* get_offset_row(
	const slice_insertion_operands &operands,
	std::int64_t start,
	std::int64_t width,
	std::int64_t row
) noexcept
{
	return operands.offsets + start + row * width;
}

/**
 * @brief Prepare one entry of a run, a slice of an accumulator pair: its
 * samples, summed over its images and shifts, and, from the first block
 * of the entry, its geometry, its row bases and its inserted shells.
 *
 * A block of the entry takes 256 elements of the stored half of the
 * slice, a thread each. The block builds the translations of 256 shifts
 * of an image at a time, one a thread, from c + t + s summed in double as
 * the CPU sums them, and every thread then applies them to its element.
 */
template <typename T, typename SampleWeight>
__global__ void __launch_bounds__(insertion_block_size)
prepare_slices_kernel(
	const slice_insertion_operands operands,
	const slice_insertion_run run,
	const double window_reach,
	const typename SampleWeight::parameters_type parameters
)
{
	using complex_type = device_complex<T>;
	using translation_type = portable::half_spectrum_translation<complex_type>;
	constexpr auto slice_input = std::size_t(2);
	constexpr auto transform_input = SampleWeight::transform_index;
	constexpr auto shift_input = SampleWeight::shift_index;
	constexpr auto weight_input = SampleWeight::weight_index;
	constexpr auto radial_input = SampleWeight::radial_index;

	// Raw storage: a type with a constructor may not be __shared__.
	__shared__ alignas(translation_type) unsigned char
		translation_storage[insertion_block_size * sizeof(translation_type)];
	__shared__ T shift_weights[insertion_block_size];
	auto *translations =
		reinterpret_cast<translation_type*>(translation_storage);

	const auto entry = static_cast<std::int64_t>(blockIdx.x);
	const auto kept = run.first_kept + entry / run.slice_count;
	const auto slice = run.first_slice + entry % run.slice_count;
	const auto n = operands.slice_extent;
	const auto h = n / 2 + 1;
	const auto input_count = static_cast<std::int64_t>(operands.input_count);
	const auto entry_count = run.kept_count * run.slice_count;
	const auto layout = make_slice_insertion_scratch(
		n,
		entry_count,
		sizeof(T),
		sizeof(slice_insertion_geometry<T>)
	);

	// The offsets of the inputs at the slice.
	std::int64_t slice_offsets[max_insertion_inputs];
	const auto *kept_row = get_offset_row(
		operands, operands.kept_start, input_count + 2, kept
	);
	const auto *slice_row = get_offset_row(
		operands, operands.slice_start, input_count, slice
	);
	for (std::int64_t input = 0; input < input_count; ++input)
	{
		slice_offsets[input] = kept_row[input] + slice_row[input];
	}

	const auto element =
		static_cast<std::int64_t>(blockIdx.y) * insertion_block_size +
		threadIdx.x;
	const bool valid = element < layout.slice_size;
	const auto row = static_cast<std::int32_t>(valid ? element / h : 0);
	const auto k_x = static_cast<std::int32_t>(valid ? element % h : 0);
	const auto k_y = row < (n + 1) / 2 ? row : row - n;
	const auto shell = valid ? portable::get_slice_shell(n, k_x, k_y) : -1;
	const bool first_block = blockIdx.y == 0;
	auto *shells = reinterpret_cast<std::uint8_t*>(
		run.scratch + layout.shells
	) + entry * layout.shell_stride;
	if (first_block)
	{
		for (auto s = static_cast<std::int32_t>(threadIdx.x); s < h;
			s += insertion_block_size)
		{
			shells[s] = 0;
		}
	}

	const auto *transform =
		operands.inputs[transform_input] + slice_offsets[transform_input];
	const auto &transform_core = operands.input_cores[transform_input];
	const auto centre = static_cast<double>(n / 2);
	const auto origin_x = centre + static_cast<double>(
		read_real<T>(transform, transform_core, 0, 3)
	);
	const auto origin_y = centre + static_cast<double>(
		read_real<T>(transform, transform_core, 1, 3)
	);

	complex_type value(T(0), T(0));
	T weight = T(0);
	bool inserts_shell = false;
	const auto &slice_core = operands.input_cores[slice_input];
	const auto &radial_core = operands.input_cores[radial_input];
	const auto &shift_core = operands.input_cores[shift_input];
	for (std::int64_t image = 0; image < operands.image_count; ++image)
	{
		std::int64_t image_offsets[max_insertion_inputs];
		const auto *image_row = get_offset_row(
			operands, operands.image_start, input_count, image
		);
		for (std::int64_t input = 0; input < input_count; ++input)
		{
			image_offsets[input] = slice_offsets[input] + image_row[input];
		}
		const auto *radial =
			operands.inputs[radial_input] + image_offsets[radial_input];
		const T sample_radial = shell >= 0
			? read_real<T>(radial, radial_core, shell, 0)
			: T(0);
		complex_type sample(T(0), T(0));
		T numerator_weight = T(0);
		T denominator_weight = T(0);
		const bool reads = shell >= 0 && sample_radial != T(0);
		if (reads)
		{
			const auto *pixel = operands.inputs[slice_input] +
				image_offsets[slice_input] + row * slice_core.get_stride(0) +
				k_x * slice_core.get_stride(1);
			const auto *parts = reinterpret_cast<const T*>(pixel);
			sample = complex_type(parts[0], parts[1]);
			const typename SampleWeight::template image_state<T> state(
				parameters, operands, image_offsets
			);
			state(k_x, k_y, numerator_weight, denominator_weight);
		}

		bool weighed = false;
		for (std::int64_t first = 0; first < operands.shift_count;
			first += insertion_block_size)
		{
			__syncthreads();
			const auto shift = first + threadIdx.x;
			T shift_weight = T(0);
			if (shift < operands.shift_count)
			{
				const auto *shift_row = get_offset_row(
					operands, operands.shift_start, input_count, shift
				);
				const auto *weights = operands.inputs[weight_input] +
					image_offsets[weight_input] + shift_row[weight_input];
				shift_weight = *reinterpret_cast<const T*>(weights);
				if (shift_weight != T(0))
				{
					const auto *shifts = operands.inputs[shift_input] +
						image_offsets[shift_input] + shift_row[shift_input];
					const auto s_x = static_cast<double>(
						read_real<T>(shifts, shift_core, 0, 0)
					);
					const auto s_y = static_cast<double>(
						read_real<T>(shifts, shift_core, 1, 0)
					);
					// exp(2 pi i k . u / n) is the translation by -u.
					new (&translations[threadIdx.x]) translation_type(
						static_cast<std::size_t>(n),
						-(origin_x + s_x),
						-(origin_y + s_y)
					);
				}
			}
			shift_weights[threadIdx.x] = shift_weight;
			__syncthreads();

			const auto chunk = operands.shift_count - first <
				insertion_block_size
				? operands.shift_count - first
				: std::int64_t(insertion_block_size);
			for (std::int64_t j = 0; j < chunk; ++j)
			{
				const auto w = shift_weights[j];
				if (w == T(0))
				{
					continue;
				}
				weighed = true;
				if (reads)
				{
					const auto factor = translations[j](k_x, k_y);
					value += (w * sample_radial * numerator_weight) *
						(sample * factor);
					weight += w * sample_radial * denominator_weight;
				}
			}
		}
		// The first block marks the shells the image inserts, a thread
		// each.
		if (first_block && weighed)
		{
			for (auto s = static_cast<std::int32_t>(threadIdx.x); s < h;
				s += insertion_block_size)
			{
				if (read_real<T>(radial, radial_core, s, 0) != T(0))
				{
					shells[s] = 1;
					inserts_shell = true;
				}
			}
		}
	}

	auto *values = reinterpret_cast<T*>(run.scratch + layout.values) +
		2 * (entry * layout.slice_size);
	auto *weights = reinterpret_cast<T*>(run.scratch + layout.weights) +
		entry * layout.slice_size;
	if (valid)
	{
		values[2 * element] = value.real();
		values[2 * element + 1] = value.imag();
		weights[element] = weight;
	}

	if (!first_block)
	{
		return;
	}
	const bool any_shell = __syncthreads_or(inserts_shell) != 0;

	const portable::slice_frame frame(
		{{
			static_cast<double>(read_real<T>(transform, transform_core, 0, 0)),
			static_cast<double>(read_real<T>(transform, transform_core, 0, 1)),
			static_cast<double>(read_real<T>(transform, transform_core, 0, 2))
		}},
		{{
			static_cast<double>(read_real<T>(transform, transform_core, 1, 0)),
			static_cast<double>(read_real<T>(transform, transform_core, 1, 1)),
			static_cast<double>(read_real<T>(transform, transform_core, 1, 2))
		}},
		static_cast<double>(operands.volume_extent) / static_cast<double>(n)
	);
	if (threadIdx.x == 0)
	{
		auto geometry = make_slice_insertion_geometry<T>(
			frame, n, operands.volume_extent, window_reach
		);
		geometry.active = geometry.active != 0 && any_shell ? 1 : 0;
		reinterpret_cast<slice_insertion_geometry<T>*>(
			run.scratch + layout.geometries
		)[entry] = geometry;
	}
	auto *row_bases = reinterpret_cast<T*>(run.scratch + layout.row_bases) +
		entry * 3 * n;
	const auto &y_step = frame.get_y_step();
	for (auto base_row = static_cast<std::int32_t>(threadIdx.x);
		base_row < n; base_row += insertion_block_size)
	{
		const auto frequency = static_cast<double>(
			base_row < (n + 1) / 2 ? base_row : base_row - n
		);
		for (int d = 0; d < 3; ++d)
		{
			row_bases[3 * base_row + d] =
				static_cast<T>(frequency * y_step[d]);
		}
	}
}

} // namespace detail

/**
 * @brief Launch the first stage of a run, for a real type and a sample
 * weight.
 */
template <typename T, typename SampleWeight>
void launch_slice_preparation(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_insertion_operands &operands,
	const slice_insertion_run &run,
	const slice_insertion_window &window,
	const void *parameters
)
{
	const auto entry_count = run.kept_count * run.slice_count;
	const auto n = static_cast<std::int64_t>(operands.slice_extent);
	const auto element_count = n * (n / 2 + 1);
	const auto chunks =
		(element_count + insertion_block_size - 1) / insertion_block_size;
	if (entry_count == 0)
	{
		return;
	}
	if (
		entry_count > static_cast<std::int64_t>(profile.get_max_grid_size()) ||
		chunks > 65535
	)
	{
		throw std::invalid_argument(
			"launch_slice_preparation: The run needs more blocks than the "
			"device takes in a grid."
		);
	}
	detail::prepare_slices_kernel<T, SampleWeight>
		<<<
			dim3(
				static_cast<unsigned>(entry_count),
				static_cast<unsigned>(chunks)
			),
			insertion_block_size,
			0,
			stream
		>>>(
			operands,
			run,
			window.reach,
			*static_cast<const typename SampleWeight::parameters_type*>(
				parameters
			)
		);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
