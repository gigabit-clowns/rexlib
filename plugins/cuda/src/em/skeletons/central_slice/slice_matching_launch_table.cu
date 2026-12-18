// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_device.hpp"
#include "slice_matching_launchers.hpp"
#include "slice_sample_gather.hpp"

#include "../../../config.hpp"
#include "../../../numerical/element_types.hpp"

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

using namespace matching;

constexpr int max_taps = static_cast<int>(REXLIB_CUDA_MAX_WINDOW_TAPS);
constexpr auto sample_stride =
	static_cast<std::int32_t>(slice_matching_layout::sample_stride);

/// A thread per element of the radial weights: its last shell with a
/// weight other than 0, and the widest of all after them.
template <typename T>
__global__ void __launch_bounds__(element_block_size) shells_kernel(
	const slice_matching_operands operands,
	std::int32_t *const last_shells
)
{
	const auto element = get_thread_element();
	if (element >= operands.radial_count)
	{
		return;
	}

	const auto *radial = operands.radial + operands.radial_offsets[element];
	const auto stride = operands.radial_core.get_stride(0);
	const auto shell_count =
		static_cast<std::int32_t>(operands.radial_core.get_extent(0));
	std::int32_t last = -1;
	for (std::int32_t shell = 0; shell < shell_count; ++shell)
	{
		if (*reinterpret_cast<const T*>(radial + shell * stride) != T(0))
		{
			last = shell;
		}
	}
	last_shells[element] = last;
	atomicMax(last_shells + operands.radial_count, last);
}

/// A thread per slice of a range: whether a hypothesis of any row uses it.
template <typename T>
__global__ void __launch_bounds__(element_block_size) uses_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const auto slot = get_thread_element();
	if (slot >= run.pairing_count * run.column_count)
	{
		return;
	}

	const auto *pairing_row = get_row(
		operands,
		slice_matching_group::pairing,
		run.first_pairing + slot / run.column_count
	);
	const auto *column_row = get_row(
		operands,
		slice_matching_group::columns,
		run.first_column + slot % run.column_count
	);
	const auto image_count = count_of(operands, slice_matching_group::images);
	const auto step = reduced_count_of(operands, slice_matching_group::images);
	bool used = false;
	for (std::int64_t image = 0; image < image_count && !used; image += step)
	{
		used = has_live_shift<T>(
			operands,
			pairing_row,
			column_row,
			get_row(operands, slice_matching_group::images, image)
		);
	}
	run.used[slot] = used ? 1 : 0;
}

/**
 * What the samples of a slice share: the frame of its transform in its
 * volume and the translation of its transform.
 */
template <typename T>
struct slice_extraction_state
{
	slice_volume_frame<T> frame;
	portable::half_spectrum_translation<device_complex<T>> phase;
};

/**
 * A thread per slice of a range: what its samples share, worked out in
 * double precision as the CPU does.
 *
 * It is a stage of its own since a thread for each sample would spend more
 * on it than on its sample, and so would a block that waited for one of
 * its threads.
 */
template <typename T>
__global__ void __launch_bounds__(element_block_size) states_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run,
	const bool coarse
)
{
	using state_type = slice_extraction_state<T>;
	static_assert(
		sizeof(state_type) <= slice_matching_layout::slice_state_bytes,
		"The scratch of a slice should hold its state."
	);

	const auto slot = get_thread_element();
	if (slot >= run.pairing_count * run.column_count || run.used[slot] == 0)
	{
		return;
	}

	const auto *pairing_row = get_row(
		operands,
		slice_matching_group::pairing,
		run.first_pairing + slot / run.column_count
	);
	const auto *column_row = get_row(
		operands,
		slice_matching_group::columns,
		run.first_column + slot % run.column_count
	);
	const auto *transform = operands.transform +
		at(pairing_row, slice_matching_column::transform) +
		at(column_row, slice_matching_column::transform);
	const auto volume =
		at(pairing_row, slice_matching_column::volume_index) +
		at(column_row, slice_matching_column::volume_index);
	const auto &core = operands.transform_core;
	const auto read = [&] (int row, int column)
	{
		return static_cast<double>(
			*reinterpret_cast<const T*>(
				transform +
				row * core.get_stride(0) +
				column * core.get_stride(1)
			)
		);
	};
	const std::array<double, 3> x_row = {{
		read(0, 0), read(0, 1), read(0, 2)
	}};
	const std::array<double, 3> y_row = {{
		read(1, 0), read(1, 1), read(1, 2)
	}};
	const auto n = operands.slice_extent;
	const auto centre = static_cast<double>(n / 2);

	state_type state;
	state.frame = make_slice_volume_frame<T>(
		operands.textures + 2 * volume,
		coarse,
		x_row,
		y_row,
		operands.volume_extent,
		n
	);
	state.phase = portable::half_spectrum_translation<device_complex<T>>(
		static_cast<std::size_t>(n),
		centre + read(0, 3),
		centre + read(1, 3)
	);
	*reinterpret_cast<state_type*>(
		run.slice_states + slot * slice_matching_layout::slice_state_bytes
	) = state;
}

/**
 * A thread per slice of a range and sample: the sample of the slice, read
 * from its prepared volume as extract_slices reads it with a radial weight
 * of 1, and moved by the translation of its transform.
 *
 * Only the slices in use are extracted, and only up to the widest last
 * shell, whose stride is filled with zeros.
 */
template <
	typename T,
	em::gridding_profile Profile,
	std::int32_t Taps,
	bool Coarse
>
__global__ void __launch_bounds__(element_block_size) extract_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run,
	const slice_window_arguments window
)
{
	using complex_type = device_complex<T>;

	const auto slot = static_cast<std::int64_t>(blockIdx.x);
	if (run.used[slot] == 0)
	{
		return;
	}
	const auto end = get_sample_end(
		operands,
		run.last_shells[operands.radial_count]
	);
	const auto k = static_cast<std::int32_t>(
		blockIdx.y * element_block_size + threadIdx.x
	);
	if (k >= round_up_to_stride(end, sample_stride))
	{
		return;
	}

	complex_type value(T(0), T(0));
	if (k < end)
	{
		const auto &state = *reinterpret_cast<
			const slice_extraction_state<T>*
		>(run.slice_states + slot * slice_matching_layout::slice_state_bytes);
		const auto sample = operands.samples[k];
		value = state.phase(sample.k_x, sample.k_y) *
			sample_slice_volume<T, Profile, Taps, Coarse>(
				window,
				state.frame,
				operands.volume_extent,
				sample.k_x,
				sample.k_y
			);
	}

	auto *out = reinterpret_cast<T*>(run.slices) +
		2 * (slot * operands.padded_sample_count + k);
	out[0] = value.real();
	out[1] = value.imag();
}

/**
 * A thread per phase table and entry: the factor of a shift along x for a
 * column, then along y for a row, as the CPU's fill_axis_phase works it
 * out: in double, whatever T is.
 *
 * A table belongs to a shift, or to a row of the run when the shifts step
 * with the rows.
 */
template <typename T>
__global__ void __launch_bounds__(element_block_size) phases_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const auto n = operands.slice_extent;
	const auto h = n / 2 + 1;
	const auto table = static_cast<std::int64_t>(blockIdx.x);
	const auto entry = static_cast<std::int32_t>(
		blockIdx.y * element_block_size + threadIdx.x
	);
	if (entry >= h + n)
	{
		return;
	}

	const auto shift_count = count_of(operands, slice_matching_group::shifts);
	std::int64_t pairing = 0;
	std::int64_t image = 0;
	if (operands.row_phases != 0)
	{
		const auto slot = table / shift_count;
		pairing = run.first_pairing + slot / run.image_count;
		image = run.first_image + slot % run.image_count;
	}
	const auto column = slice_matching_column::shift;
	const auto *shift = operands.shift +
		at(get_row(operands, slice_matching_group::pairing, pairing), column) +
		at(get_row(operands, slice_matching_group::columns, 0), column) +
		at(get_row(operands, slice_matching_group::images, image), column) +
		at(
			get_row(
				operands, slice_matching_group::shifts, table % shift_count
			),
			column
		);

	const bool along_x = entry < h;
	const auto index = along_x ? entry : entry - h;
	const auto frequency = index <= n / 2 ? index : index - n;
	const auto value = static_cast<double>(
		*reinterpret_cast<const T*>(
			shift + (along_x ? 0 : operands.shift_core.get_stride(0))
		)
	);
	// exp(2 pi i k s / n) is the translation by -s.
	const portable::half_spectrum_translation<device_complex<double>>
		translation(static_cast<std::size_t>(n), -value, 0.0);
	const auto factor = translation(frequency, 0);

	auto *out = reinterpret_cast<T*>(run.phases) + 2 * (table * (h + n) + entry);
	out[0] = static_cast<T>(factor.real());
	out[1] = static_cast<T>(factor.imag());
}

template <typename T>
void launch_shells(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	// The widest starts below every shell.
	REXLIB_CUDA_CHECK(
		cudaMemsetAsync(
			run.last_shells + operands.radial_count,
			0xff,
			sizeof(std::int32_t),
			stream
		)
	);
	shells_kernel<T>
		<<<
			count_element_blocks(profile, operands.radial_count),
			element_block_size,
			0,
			stream
		>>>(operands, run.last_shells);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
void launch_uses(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	uses_kernel<T>
		<<<
			count_element_blocks(
				profile, run.pairing_count * run.column_count
			),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <
	typename T,
	em::gridding_profile Profile,
	std::int32_t Taps,
	bool Coarse
>
void launch_extract(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	const slice_window_arguments &window
)
{
	const auto slices = run.pairing_count * run.column_count;
	states_kernel<T>
		<<<
			count_element_blocks(profile, slices),
			element_block_size,
			0,
			stream
		>>>(operands, run, Coarse);
	REXLIB_CUDA_CHECK( cudaGetLastError() );

	const auto sample_blocks =
		(operands.padded_sample_count + element_block_size - 1) /
		element_block_size;
	extract_kernel<T, Profile, Taps, Coarse>
		<<<
			dim3(
				check_grid_width(profile, slices),
				check_grid_extent(sample_blocks)
			),
			element_block_size,
			0,
			stream
		>>>(operands, run, window);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
void launch_phases(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto shift_count = operands.counts[
		static_cast<int>(slice_matching_group::shifts)
	];
	const auto table_count = operands.row_phases != 0
		? run.pairing_count * run.image_count * shift_count
		: shift_count;
	const auto n = static_cast<std::int64_t>(operands.slice_extent);
	const auto entry_blocks =
		(n + n / 2 + 1 + element_block_size - 1) / element_block_size;
	phases_kernel<T>
		<<<
			dim3(
				check_grid_width(profile, table_count),
				check_grid_extent(entry_blocks)
			),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
constexpr slice_matching_stages make_stages() noexcept
{
	return {
		&launch_shells<T>,
		&launch_uses<T>,
		&launch_phases<T>
	};
}

/// The extractions of a real type with the Kaiser-Bessel windows, by tap
/// count from 1.
template <typename T, std::int32_t... Taps>
constexpr std::array<slice_matching_extract_launcher, sizeof...(Taps)>
make_kaiser_bessel_extractions(std::integer_sequence<std::int32_t, Taps...>)
	noexcept
{
	return {{
		&launch_extract<
			T, em::gridding_profile::kaiser_bessel, Taps + 1, false
		>...
	}};
}

template <typename T>
slice_matching_extract_launcher find_extraction(
	em::gridding_profile profile,
	std::size_t tap_count
) noexcept
{
	static constexpr auto kaiser_bessel = make_kaiser_bessel_extractions<T>(
		std::make_integer_sequence<std::int32_t, max_taps>()
	);

	switch (profile)
	{
	case em::gridding_profile::box:
		return tap_count == 1
			? &launch_extract<T, em::gridding_profile::box, 1, false>
			: nullptr;
	case em::gridding_profile::triangle:
		return tap_count == 2
			? &launch_extract<T, em::gridding_profile::triangle, 2, false>
			: nullptr;
	case em::gridding_profile::kaiser_bessel:
	default:
		return tap_count >= 1 && tap_count <= kaiser_bessel.size()
			? kaiser_bessel[tap_count - 1]
			: nullptr;
	}
}

} // anonymous namespace

const slice_matching_stages* slice_matching_launchers::find(
	numerical_type real_type
) noexcept
{
	static constexpr slice_matching_stages single = make_stages<float>();
	static constexpr slice_matching_stages wide = make_stages<double>();

	switch (real_type)
	{
	case numerical_type::float32:
		return &single;
	case numerical_type::float64:
		return &wide;
	default:
		return nullptr;
	}
}

slice_matching_extract_launcher slice_matching_launchers::find_extract(
	numerical_type real_type,
	em::gridding_profile profile,
	std::size_t tap_count
) noexcept
{
	switch (real_type)
	{
	case numerical_type::float32:
		return find_extraction<float>(profile, tap_count);
	case numerical_type::float64:
		return find_extraction<double>(profile, tap_count);
	default:
		return nullptr;
	}
}

slice_matching_extract_launcher
slice_matching_launchers::get_coarse_extract() noexcept
{
	return &launch_extract<float, em::gridding_profile::triangle, 2, true>;
}

} // namespace cuda
} // namespace rexlib
