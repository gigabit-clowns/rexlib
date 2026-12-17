// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_device.hpp"
#include "slice_matching_launchers.hpp"
#include "slice_sample_gather.hpp"
#include "slice_tile_product.hpp"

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
constexpr auto list_chunk =
	static_cast<std::int32_t>(slice_matching_layout::list_chunk);
constexpr auto sample_stride =
	static_cast<std::int32_t>(slice_matching_layout::sample_stride);

/// The images a block of the power takes, and its columns, a thread each.
constexpr std::int32_t power_images = 8;
constexpr std::int32_t power_columns = 128;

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

/// A thread per image and column of a run: whether a hypothesis of theirs
/// is live.
template <typename T>
__global__ void __launch_bounds__(element_block_size) live_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const auto index = get_thread_element();
	const auto pair_count = run.image_count * run.column_count;
	if (index >= run.pairing_count * pair_count)
	{
		return;
	}

	const auto pair = index % pair_count;
	run.live[index] = has_live_shift<T>(
		operands,
		get_row(
			operands,
			slice_matching_group::pairing,
			run.first_pairing + index / pair_count
		),
		get_row(
			operands,
			slice_matching_group::columns,
			run.first_column + pair % run.column_count
		),
		get_row(
			operands,
			slice_matching_group::images,
			run.first_image + pair / run.column_count
		)
	) ? 1 : 0;
}

/// A thread per row group and column of a run: whether an image of the
/// group has a live hypothesis with the column.
__global__ void __launch_bounds__(element_block_size) flags_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const auto index = get_thread_element();
	const auto list_size = run.row_group_count * run.column_count;
	if (index >= run.pairing_count * list_size)
	{
		return;
	}

	const auto pairing_slot = index / list_size;
	const auto row_group =
		run.first_row_group + index % list_size / run.column_count;
	const auto column_slot = index % run.column_count;
	const auto first =
		get_first_image(operands, row_group) - run.first_image;
	const auto count = get_image_count(operands, row_group);
	std::uint8_t flag = 0;
	for (std::int32_t image = 0; image < count; ++image)
	{
		flag |= run.live[
			get_image_slot(run, pairing_slot, first + image) *
			run.column_count + column_slot
		];
	}
	run.flags[index] = flag;
}

/// A thread per row group of a run and chunk of columns: the flags of the
/// chunk that are set.
__global__ void __launch_bounds__(element_block_size) counts_kernel(
	const slice_matching_device_run run
)
{
	const auto chunk_count = (run.column_count + list_chunk - 1) / list_chunk;
	const auto index = get_thread_element();
	if (index >= run.pairing_count * run.row_group_count * chunk_count)
	{
		return;
	}

	const auto list = index / chunk_count;
	const auto chunk = index % chunk_count;
	const auto *flags = run.flags + list * run.column_count;
	std::int32_t count = 0;
	for (
		auto column = chunk * list_chunk;
		column < run.column_count && column < (chunk + 1) * list_chunk;
		++column
	)
	{
		count += flags[column];
	}
	run.counts[list * (chunk_count + 1) + chunk] = count;
}

/// A thread per row group and column of a run: a column whose flag is set
/// writes itself at its rank in the list of the group, and the first one
/// counts the list.
__global__ void __launch_bounds__(element_block_size) lists_kernel(
	const slice_matching_device_run run
)
{
	const auto chunk_count = (run.column_count + list_chunk - 1) / list_chunk;
	const auto index = get_thread_element();
	if (index >= run.pairing_count * run.row_group_count * run.column_count)
	{
		return;
	}

	const auto list = index / run.column_count;
	const auto column = index % run.column_count;
	const auto *flags = run.flags + list * run.column_count;
	auto *counts = run.counts + list * (chunk_count + 1);
	if (column == 0)
	{
		std::int32_t total = 0;
		for (std::int64_t chunk = 0; chunk < chunk_count; ++chunk)
		{
			total += counts[chunk];
		}
		counts[chunk_count] = total;
	}
	if (flags[column] != 0)
	{
		std::int32_t rank = 0;
		const auto chunk = column / list_chunk;
		for (std::int64_t before = 0; before < chunk; ++before)
		{
			rank += counts[before];
		}
		for (auto before = chunk * list_chunk; before < column; ++before)
		{
			rank += flags[before];
		}
		run.lists[list * run.column_count + rank] =
			static_cast<std::int32_t>(column);
	}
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

/**
 * A block per pairing, power_images images, power_columns columns and
 * part, a thread per column: for each image with a live hypothesis with
 * the column, the sum over the samples of the part of the weight of the
 * image times |S|^2, in T and in the order of the samples.
 *
 * The weights of a stride of the images are laid in shared memory. An
 * image is read up to its own last shell: where the images of the block
 * end at different samples, a sample past the end of an image is left out
 * of its sum whatever the slice holds there.
 */
template <typename T>
__global__ void __launch_bounds__(power_columns) power_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	// Per sample of a stride, the weights of the images.
	__shared__ sample_pair<T> weights[sample_stride * 2];

	const auto groups =
		(run.image_count + power_images - 1) / power_images;
	const auto pairing_slot = static_cast<std::int64_t>(blockIdx.x) / groups;
	const auto first_image =
		static_cast<std::int64_t>(blockIdx.x) % groups * power_images;
	const auto column = static_cast<std::int64_t>(blockIdx.y) * power_columns +
		threadIdx.x;
	const auto part = static_cast<std::int32_t>(blockIdx.z);
	const auto samples = operands.padded_sample_count;

	std::int32_t ends[power_images];
	bool lives[power_images];
	std::int32_t widest_end = 0;
	std::int32_t narrowest_end = samples;
	bool live = false;
#pragma unroll
	for (int g = 0; g < power_images; ++g)
	{
		const auto image = first_image + g;
		ends[g] = 0;
		lives[g] = false;
		if (image < run.image_count)
		{
			const auto slot = get_image_slot(run, pairing_slot, image);
			ends[g] = run.row_ends[slot];
			lives[g] = column < run.column_count &&
				run.live[slot * run.column_count + column] != 0;
			widest_end = ends[g] > widest_end ? ends[g] : widest_end;
			narrowest_end = ends[g] < narrowest_end ? ends[g] : narrowest_end;
		}
		live = live || lives[g];
	}

	const auto first = part * operands.part_samples;
	auto stop = round_up_to_stride(widest_end, sample_stride);
	stop = stop < first + operands.part_samples
		? stop
		: first + operands.part_samples;
	if (first >= stop)
	{
		// No image of the block reads the part.
		return;
	}

	const auto *slice = reinterpret_cast<const sample_pair<T>*>(
		run.slices +
		(live ? get_slice_slot(run, pairing_slot, column) : 0) *
		samples * 2 * static_cast<std::int64_t>(sizeof(T))
	);
	// The thread stores the weight of an image for a sample of the stride.
	const auto weight_image =
		first_image + static_cast<std::int32_t>(threadIdx.x) / sample_stride;
	const auto weight_sample =
		static_cast<std::int32_t>(threadIdx.x) % sample_stride;
	const T *weight_row = weight_image < run.image_count
		? reinterpret_cast<const T*>(run.row_weights) +
			get_image_slot(run, pairing_slot, weight_image) * samples +
			weight_sample
		: nullptr;
	auto *weight_slot = reinterpret_cast<T*>(weights) +
		weight_sample * power_images +
		static_cast<std::int32_t>(threadIdx.x) / sample_stride;

	T sums[power_images];
#pragma unroll
	for (int g = 0; g < power_images; ++g)
	{
		sums[g] = T(0);
	}

	T next_weight = weight_row != nullptr ? weight_row[first] : T(0);
	for (auto start = first; start < stop; start += sample_stride)
	{
		*weight_slot = next_weight;
		__syncthreads();
		if (weight_row != nullptr && start + sample_stride < stop)
		{
			next_weight = weight_row[start + sample_stride];
		}
		if (live)
		{
			const bool whole = start + sample_stride <= narrowest_end;
#pragma unroll
			for (int pair = 0; pair < sample_stride / 2; ++pair)
			{
				const auto value = slice[start / 2 + pair];
				const T squares[2] = {
					value.x * value.x + value.y * value.y,
					value.z * value.z + value.w * value.w
				};
#pragma unroll
				for (int k = 0; k < 2; ++k)
				{
					const auto *sample_weights = reinterpret_cast<const T*>(
						weights
					) + (pair * 2 + k) * power_images;
#pragma unroll
					for (int g = 0; g < power_images; ++g)
					{
						const auto square =
							whole || start + pair * 2 + k < ends[g]
								? squares[k]
								: T(0);
						sums[g] += sample_weights[g] * square;
					}
				}
			}
		}
		__syncthreads();
	}

#pragma unroll
	for (int g = 0; g < power_images; ++g)
	{
		if (lives[g])
		{
			const auto pair =
				get_image_slot(run, pairing_slot, first_image + g) *
				run.column_count + column;
			reinterpret_cast<T*>(run.power_parts)[
				pair * operands.part_count + part
			] = sums[g];
		}
	}
}

/**
 * A block per pairing, row group, tile of its rows, tile of its list of
 * columns and part: for each row and column of the tile, the sum over the
 * samples of the part of Re(conj(S) Q p), in T and in the order of the
 * samples.
 *
 * A row is a shift of an image of the row group: Q of the image times the
 * factors of the shift along x and along y. The block stops at the widest
 * last shell of its rows.
 *
 * @tparam Product The inner product of the tile. See core_tile_product.
 */
template <typename Product>
__global__ void __launch_bounds__(Product::threads) product_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	using T = typename Product::real_type;
	constexpr int Rows = Product::rows;
	constexpr int Columns = Product::columns;
	constexpr int Chunks = Product::chunks;
	constexpr int Threads = Product::threads;
	constexpr int stride = Chunks * 2;
	// The chunks of a stride a thread fetches for a row and for a column.
	constexpr int row_step = Threads / Rows;
	constexpr int row_fetches = (Chunks * Rows + Threads - 1) / Threads;
	constexpr int column_step = Threads / Columns;
	constexpr int column_fetches = (Chunks * Columns + Threads - 1) / Threads;

	__shared__ sample_pair<T> left[Chunks * Rows];
	__shared__ sample_pair<T> right[Chunks * Columns];

	const auto shift_count = count_of(operands, slice_matching_group::shifts);
	const auto row_tiles =
		(operands.row_group_images * shift_count + Rows - 1) / Rows;
	const auto row_tile = static_cast<std::int64_t>(blockIdx.x) % row_tiles;
	const auto list = static_cast<std::int64_t>(blockIdx.x) / row_tiles;
	const auto pairing_slot = list / run.row_group_count;
	const auto row_group = run.first_row_group + list % run.row_group_count;
	const auto column_tile = static_cast<std::int64_t>(blockIdx.y);
	const auto part = static_cast<std::int32_t>(blockIdx.z);

	const auto chunk_count = (run.column_count + list_chunk - 1) / list_chunk;
	const auto live_count = static_cast<std::int64_t>(
		run.counts[list * (chunk_count + 1) + chunk_count]
	);
	const auto image_count = get_image_count(operands, row_group);
	const auto first_row = row_tile * Rows;
	if (
		column_tile * Columns >= live_count ||
		first_row >= image_count * shift_count
	)
	{
		return;
	}

	// The images of the rows of the tile, and the widest of their ends.
	const auto first_image =
		get_first_image(operands, row_group) - run.first_image;
	const auto first_tile_image = first_row / shift_count;
	auto last_tile_image = (first_row + Rows - 1) / shift_count;
	last_tile_image =
		last_tile_image < image_count ? last_tile_image : image_count - 1;
	std::int32_t widest_end = 0;
	for (auto image = first_tile_image; image <= last_tile_image; ++image)
	{
		const auto end =
			run.row_ends[get_image_slot(run, pairing_slot, first_image + image)];
		widest_end = end > widest_end ? end : widest_end;
	}
	const auto first = part * operands.part_samples;
	auto stop = round_up_to_stride(widest_end, sample_stride);
	stop = stop < first + operands.part_samples
		? stop
		: first + operands.part_samples;
	if (first >= stop)
	{
		// No row of the tile reads the part.
		return;
	}

	const auto n = operands.slice_extent;
	const auto h = n / 2 + 1;
	const auto samples = static_cast<std::int64_t>(operands.padded_sample_count);
	const auto complex_size = 2 * static_cast<std::int64_t>(sizeof(T));

	// The row and the column the thread fetches.
	const sample_pair<T> *row_samples = nullptr;
	const T *phases_x = nullptr;
	const T *phases_y = nullptr;
	{
		const auto row = first_row + static_cast<int>(threadIdx.x) % Rows;
		const auto image = row / shift_count;
		if (image < image_count)
		{
			const auto slot =
				get_image_slot(run, pairing_slot, first_image + image);
			const auto shift = row % shift_count;
			row_samples = reinterpret_cast<const sample_pair<T>*>(
				run.row_samples + slot * samples * complex_size
			);
			const auto table = operands.row_phases != 0
				? slot * shift_count + shift
				: shift;
			phases_x = reinterpret_cast<const T*>(run.phases) +
				2 * (table * (h + n));
			phases_y = phases_x + 2 * h;
		}
	}
	const sample_pair<T> *column_samples = nullptr;
	{
		const auto position =
			column_tile * Columns + static_cast<int>(threadIdx.x) % Columns;
		if (position < live_count)
		{
			const auto column = run.lists[list * run.column_count + position];
			column_samples = reinterpret_cast<const sample_pair<T>*>(
				run.slices +
				get_slice_slot(run, pairing_slot, column) *
				samples * complex_size
			);
		}
	}

	// Q p of the chunks of a stride of the row: each of the two samples of
	// a chunk times the factors of its column and of its row.
	const auto fetch_rows = [&] (
		sample_pair<T> (&values)[row_fetches],
		std::int32_t start
	)
	{
#pragma unroll
		for (int e = 0; e < row_fetches; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Rows + e * row_step;
			values[e] = sample_pair<T>{ T(0), T(0), T(0), T(0) };
			if (row_samples != nullptr && chunk < Chunks)
			{
				const auto index = start / 2 + chunk;
				const auto a = row_samples[index];
				T factors[4];
#pragma unroll
				for (int k = 0; k < 2; ++k)
				{
					const auto sample = operands.samples[2 * index + k];
					const auto *x = phases_x + 2 * sample.k_x;
					const auto *y = phases_y +
						2 * (sample.k_y < 0 ? sample.k_y + n : sample.k_y);
					factors[2 * k] = x[0] * y[0] - x[1] * y[1];
					factors[2 * k + 1] = x[0] * y[1] + x[1] * y[0];
				}
				values[e].x = a.x * factors[0] - a.y * factors[1];
				values[e].y = a.x * factors[1] + a.y * factors[0];
				values[e].z = a.z * factors[2] - a.w * factors[3];
				values[e].w = a.z * factors[3] + a.w * factors[2];
			}
		}
	};
	const auto fetch_columns = [&] (
		sample_pair<T> (&values)[column_fetches],
		std::int32_t start
	)
	{
#pragma unroll
		for (int e = 0; e < column_fetches; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Columns + e * column_step;
			values[e] = column_samples != nullptr && chunk < Chunks
				? column_samples[start / 2 + chunk]
				: sample_pair<T>{ T(0), T(0), T(0), T(0) };
		}
	};

	Product product;
	// Whether a sum of the thread is written: its first row and its first
	// column are the least of its own. A thread without one adds nothing,
	// which spares a tile with few columns most of its warps.
	const bool adds =
		(first_row + product.get_row(0)) / shift_count < image_count &&
		column_tile * Columns + product.get_column(0) < live_count;
	sample_pair<T> next_rows[row_fetches];
	sample_pair<T> next_columns[column_fetches];
	fetch_rows(next_rows, first);
	fetch_columns(next_columns, first);
	for (auto start = first; start < stop; start += stride)
	{
		// The fetch of a stride is issued before the products of the one
		// before it.
#pragma unroll
		for (int e = 0; e < row_fetches; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Rows + e * row_step;
			if (chunk < Chunks)
			{
				left[chunk * Rows + static_cast<int>(threadIdx.x) % Rows] =
					next_rows[e];
			}
		}
#pragma unroll
		for (int e = 0; e < column_fetches; ++e)
		{
			const auto chunk =
				static_cast<int>(threadIdx.x) / Columns + e * column_step;
			if (chunk < Chunks)
			{
				right[
					chunk * Columns + static_cast<int>(threadIdx.x) % Columns
				] = next_columns[e];
			}
		}
		__syncthreads();
		if (start + stride < stop)
		{
			fetch_rows(next_rows, start + stride);
			fetch_columns(next_columns, start + stride);
		}
		if (adds)
		{
			product.add(left, right);
		}
		__syncthreads();
	}

	auto *parts = reinterpret_cast<T*>(run.cross_parts);
#pragma unroll
	for (int i = 0; i < Product::own_rows; ++i)
	{
		const auto row = first_row + product.get_row(i);
		const auto image = row / shift_count;
		if (image >= image_count)
		{
			continue;
		}
		const auto row_slot =
			get_image_slot(run, pairing_slot, first_image + image) *
			shift_count + row % shift_count;
#pragma unroll
		for (int j = 0; j < Product::own_columns; ++j)
		{
			const auto position = column_tile * Columns + product.get_column(j);
			if (position < live_count)
			{
				const auto column =
					run.lists[list * run.column_count + position];
				parts[
					(row_slot * run.column_count + column) *
					operands.part_count + part
				] = product.get_sum(i, j);
			}
		}
	}
}

/// The kept elements of a group that a range of its elements touches.
struct kept_range
{
	std::int64_t first;
	std::int64_t count;
};

__device__ inline kept_range get_kept_range(
	std::int64_t first,
	std::int64_t count,
	std::int64_t reduced_count
) noexcept
{
	const auto first_kept = first / reduced_count;
	return { first_kept, (first + count - 1) / reduced_count - first_kept + 1 };
}

/// The elements of a kept element of a group within a range.
__device__ inline kept_range clip_reduced(
	std::int64_t kept,
	std::int64_t reduced_count,
	std::int64_t first,
	std::int64_t count
) noexcept
{
	const auto low = kept * reduced_count;
	const auto high = low + reduced_count;
	const auto begin = low > first ? low : first;
	const auto end = high < first + count ? high : first + count;
	return { begin, end - begin };
}

/// An element of the output among those a run touches: the kept element
/// of each group, and whether its score to add to is scored.
template <typename T>
struct fold_element
{
	std::int64_t pairing;
	std::int64_t column;
	std::int64_t image;
	std::int64_t shift;
	const char *prior;
	char *output;
	/// Its position among all the elements of the output.
	std::int64_t index;

	__device__ fold_element(
		const slice_matching_operands &operands,
		std::int64_t kept_pairing,
		std::int64_t kept_column,
		std::int64_t kept_image,
		std::int64_t kept_shift
	) noexcept
		: pairing(kept_pairing)
		, column(kept_column)
		, image(kept_image)
		, shift(kept_shift)
	{
		const auto reduced = [&] (slice_matching_group group)
		{
			return reduced_count_of(operands, group);
		};
		const auto kept = [&] (slice_matching_group group)
		{
			return count_of(operands, group) / reduced(group);
		};
		const auto *pairing_row = get_row(
			operands,
			slice_matching_group::pairing,
			pairing * reduced(slice_matching_group::pairing)
		);
		const auto *column_row = get_row(
			operands,
			slice_matching_group::columns,
			column * reduced(slice_matching_group::columns)
		);
		const auto *image_row = get_row(
			operands,
			slice_matching_group::images,
			image * reduced(slice_matching_group::images)
		);
		const auto *shift_row = get_row(
			operands,
			slice_matching_group::shifts,
			shift * reduced(slice_matching_group::shifts)
		);
		const auto offset = [&] (slice_matching_column which)
		{
			return at(pairing_row, which) + at(column_row, which) +
				at(image_row, which) + at(shift_row, which);
		};
		prior = operands.prior + offset(slice_matching_column::prior);
		output = operands.output + offset(slice_matching_column::output);
		index =
			((pairing * kept(slice_matching_group::columns) + column) *
				kept(slice_matching_group::images) + image) *
			kept(slice_matching_group::shifts) + shift;
	}

	__device__ T get_prior() const noexcept
	{
		return *reinterpret_cast<const T*>(prior);
	}

	/// Write the score of the element from what the matching adds to it,
	/// or add that to its sum across runs.
	__device__ void add(
		const slice_matching_operands &operands,
		const slice_matching_device_run &run,
		double sum
	) const noexcept
	{
		if (operands.accumulates != 0)
		{
			run.sums[index] += sum;
		}
		else
		{
			*reinterpret_cast<T*>(output) =
				static_cast<T>(static_cast<double>(get_prior()) + sum);
		}
	}

	/// Leave the score of an element that is not scored as it is added to.
	__device__ void skip(const slice_matching_operands &operands) const noexcept
	{
		if (operands.accumulates == 0)
		{
			*reinterpret_cast<T*>(output) = get_prior();
		}
	}
};

/// What the hypotheses of a slice with the reduced rows of a kept image
/// and a kept shift add: for each, twice the parts of its cross term minus
/// those of its power, each summed in double in the order of the parts up
/// to the last shell of its image.
template <typename T>
__device__ inline double sum_rows(
	const slice_matching_operands &operands,
	const slice_matching_device_run &run,
	std::int64_t pairing_slot,
	std::int64_t column_slot,
	std::int64_t kept_image,
	std::int64_t kept_shift
) noexcept
{
	const auto shift_count = count_of(operands, slice_matching_group::shifts);
	const auto reduced_shifts =
		reduced_count_of(operands, slice_matching_group::shifts);
	const auto images = clip_reduced(
		kept_image,
		reduced_count_of(operands, slice_matching_group::images),
		run.first_image,
		run.image_count
	);
	const auto *cross_parts = reinterpret_cast<const T*>(run.cross_parts);
	const auto *power_parts = reinterpret_cast<const T*>(run.power_parts);

	double sum = 0.0;
	for (std::int64_t i = 0; i < images.count; ++i)
	{
		const auto slot = get_image_slot(
			run, pairing_slot, images.first + i - run.first_image
		);
		const auto part_end = get_part_end(operands, run.row_ends[slot]);
		const auto *power = power_parts +
			(slot * run.column_count + column_slot) * operands.part_count;
		for (std::int64_t r = 0; r < reduced_shifts; ++r)
		{
			const auto shift = kept_shift * reduced_shifts + r;
			const auto *cross = cross_parts +
				((slot * shift_count + shift) * run.column_count +
					column_slot) * operands.part_count;
			double cross_sum = 0.0;
			double power_sum = 0.0;
			for (std::int32_t part = 0; part < part_end; ++part)
			{
				cross_sum += static_cast<double>(cross[part]);
				power_sum += static_cast<double>(power[part]);
			}
			sum += 2.0 * cross_sum - power_sum;
		}
	}
	return sum;
}

/// The kept elements of each group a run touches.
struct fold_ranges
{
	kept_range pairing;
	kept_range columns;
	kept_range images;
	std::int64_t shift_count;

	__device__ fold_ranges(
		const slice_matching_operands &operands,
		const slice_matching_device_run &run
	) noexcept
		: pairing(get_kept_range(
			run.first_pairing,
			run.pairing_count,
			reduced_count_of(operands, slice_matching_group::pairing)
		))
		, columns(get_kept_range(
			run.first_column,
			run.column_count,
			reduced_count_of(operands, slice_matching_group::columns)
		))
		, images(get_kept_range(
			run.first_image,
			run.image_count,
			reduced_count_of(operands, slice_matching_group::images)
		))
		, shift_count(
			count_of(operands, slice_matching_group::shifts) /
			reduced_count_of(operands, slice_matching_group::shifts)
		)
	{
	}

	__device__ std::int64_t get_count() const noexcept
	{
		return pairing.count * columns.count * images.count * shift_count;
	}

	/// The element of an index among those the run touches.
	template <typename T>
	__device__ fold_element<T> get_element(
		const slice_matching_operands &operands,
		std::int64_t index
	) const noexcept
	{
		const auto shift = index % shift_count;
		index /= shift_count;
		const auto image = images.first + index % images.count;
		index /= images.count;
		return fold_element<T>(
			operands,
			pairing.first + index / columns.count,
			columns.first + index % columns.count,
			image,
			shift
		);
	}
};

/// A thread per element of the output a run touches: what its hypotheses
/// of the run add, slice by slice and row by row.
template <typename T>
__global__ void __launch_bounds__(element_block_size) fold_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const fold_ranges ranges(operands, run);
	const auto index = get_thread_element();
	if (index >= ranges.get_count())
	{
		return;
	}

	const auto element = ranges.get_element<T>(operands, index);
	if (is_skipped(element.get_prior()))
	{
		element.skip(operands);
		return;
	}

	const auto pairings = clip_reduced(
		element.pairing,
		reduced_count_of(operands, slice_matching_group::pairing),
		run.first_pairing,
		run.pairing_count
	);
	const auto columns = clip_reduced(
		element.column,
		reduced_count_of(operands, slice_matching_group::columns),
		run.first_column,
		run.column_count
	);
	double sum = 0.0;
	for (std::int64_t p = 0; p < pairings.count; ++p)
	{
		for (std::int64_t c = 0; c < columns.count; ++c)
		{
			sum += sum_rows<T>(
				operands,
				run,
				pairings.first + p - run.first_pairing,
				columns.first + c - run.first_column,
				element.image,
				element.shift
			);
		}
	}
	element.add(operands, run, sum);
}

/// A thread per slice of a run, kept image it touches and kept shift: what
/// the reduced rows of the kept image and shift add with the slice.
template <typename T>
__global__ void __launch_bounds__(element_block_size) fold_rows_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const fold_ranges ranges(operands, run);
	const auto per_slice = ranges.images.count * ranges.shift_count;
	const auto index = get_thread_element();
	if (index >= run.pairing_count * run.column_count * per_slice)
	{
		return;
	}

	const auto slot = index / per_slice;
	const auto pairing_slot = slot / run.column_count;
	const auto column_slot = slot % run.column_count;
	const auto kept_image =
		ranges.images.first + index % per_slice / ranges.shift_count;
	const auto kept_shift = index % ranges.shift_count;
	const fold_element<T> element(
		operands,
		(run.first_pairing + pairing_slot) /
			reduced_count_of(operands, slice_matching_group::pairing),
		(run.first_column + column_slot) /
			reduced_count_of(operands, slice_matching_group::columns),
		kept_image,
		kept_shift
	);
	if (is_skipped(element.get_prior()))
	{
		return;
	}
	run.column_sums[index] = sum_rows<T>(
		operands, run, pairing_slot, column_slot, kept_image, kept_shift
	);
}

/// A thread per element of the output a run touches: the sums of its
/// slices of the run, in order.
template <typename T>
__global__ void __launch_bounds__(element_block_size) fold_columns_kernel(
	const slice_matching_operands operands,
	const slice_matching_device_run run
)
{
	const fold_ranges ranges(operands, run);
	const auto index = get_thread_element();
	if (index >= ranges.get_count())
	{
		return;
	}

	const auto element = ranges.get_element<T>(operands, index);
	if (is_skipped(element.get_prior()))
	{
		element.skip(operands);
		return;
	}

	const auto pairings = clip_reduced(
		element.pairing,
		reduced_count_of(operands, slice_matching_group::pairing),
		run.first_pairing,
		run.pairing_count
	);
	const auto columns = clip_reduced(
		element.column,
		reduced_count_of(operands, slice_matching_group::columns),
		run.first_column,
		run.column_count
	);
	const auto per_slice = ranges.images.count * ranges.shift_count;
	const auto within =
		(element.image - ranges.images.first) * ranges.shift_count +
		element.shift;
	double sum = 0.0;
	for (std::int64_t p = 0; p < pairings.count; ++p)
	{
		for (std::int64_t c = 0; c < columns.count; ++c)
		{
			const auto slot = get_slice_slot(
				run,
				pairings.first + p - run.first_pairing,
				columns.first + c - run.first_column
			);
			sum += run.column_sums[slot * per_slice + within];
		}
	}
	element.add(operands, run, sum);
}

/// A thread per element of the output: its score from its sum across the
/// runs.
template <typename T>
__global__ void __launch_bounds__(element_block_size) finish_kernel(
	const slice_matching_operands operands,
	const double *const sums
)
{
	const auto kept = [&] (slice_matching_group group)
	{
		return count_of(operands, group) / reduced_count_of(operands, group);
	};
	const auto shift_count = kept(slice_matching_group::shifts);
	const auto image_count = kept(slice_matching_group::images);
	const auto column_count = kept(slice_matching_group::columns);
	auto index = get_thread_element();
	if (
		index >= kept(slice_matching_group::pairing) * column_count *
			image_count * shift_count
	)
	{
		return;
	}

	const auto sum = sums[index];
	const auto shift = index % shift_count;
	index /= shift_count;
	const auto image = index % image_count;
	index /= image_count;
	const fold_element<T> element(
		operands, index / column_count, index % column_count, image, shift
	);
	const auto prior = element.get_prior();
	*reinterpret_cast<T*>(element.output) = is_skipped(prior)
		? prior
		: static_cast<T>(static_cast<double>(prior) + sum);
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

/// The blocks a grid takes along its first axis, checked.
unsigned check_grid_width(const device_profile &profile, std::int64_t blocks)
{
	if (blocks > static_cast<std::int64_t>(profile.get_max_grid_size()))
	{
		throw std::invalid_argument(
			"slice matching: A run needs more blocks than the device takes "
			"in a grid."
		);
	}
	return static_cast<unsigned>(blocks);
}

/// The blocks a grid takes along its second or third axis, checked.
unsigned check_grid_extent(std::int64_t blocks)
{
	if (blocks > slice_matching_layout::max_grid_extent)
	{
		throw std::invalid_argument(
			"slice matching: A run needs more blocks than a grid takes "
			"along an axis."
		);
	}
	return static_cast<unsigned>(blocks);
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
void launch_mark(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto list_count = run.pairing_count * run.row_group_count;
	const auto chunk_count = (run.column_count + list_chunk - 1) / list_chunk;
	live_kernel<T>
		<<<
			count_element_blocks(
				profile,
				run.pairing_count * run.image_count * run.column_count
			),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	flags_kernel
		<<<
			count_element_blocks(profile, list_count * run.column_count),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	counts_kernel
		<<<
			count_element_blocks(profile, list_count * chunk_count),
			element_block_size,
			0,
			stream
		>>>(run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	lists_kernel
		<<<
			count_element_blocks(profile, list_count * run.column_count),
			element_block_size,
			0,
			stream
		>>>(run);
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
void launch_power(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto groups = (run.image_count + power_images - 1) / power_images;
	power_kernel<T>
		<<<
			dim3(
				check_grid_width(profile, run.pairing_count * groups),
				check_grid_extent(
					(run.column_count + power_columns - 1) / power_columns
				),
				check_grid_extent(operands.part_count)
			),
			power_columns,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename Product>
void launch_product_of(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto shift_count = operands.counts[
		static_cast<int>(slice_matching_group::shifts)
	];
	const auto row_tiles =
		(operands.row_group_images * shift_count + Product::rows - 1) /
		Product::rows;
	product_kernel<Product>
		<<<
			dim3(
				check_grid_width(
					profile,
					run.pairing_count * run.row_group_count * row_tiles
				),
				check_grid_extent(
					(run.column_count + Product::columns - 1) /
					Product::columns
				),
				check_grid_extent(operands.part_count)
			),
			Product::threads,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/// The tiles of the product of a real type, by ascending rows, and the
/// products that take them.
template <typename T>
struct product_shapes;

template <>
struct product_shapes<float>
{
	static constexpr std::array<slice_matching_tile, 3> tiles = {{
		{ 8, 128 }, { 32, 128 }, { 128, 64 }
	}};

	static void launch(
		cudaStream_t stream,
		const device_profile &profile,
		const slice_matching_operands &operands,
		const slice_matching_device_run &run
	)
	{
		switch (operands.tile_rows)
		{
		case 8:
			launch_product_of<core_tile_product<float, 8, 128, 4, 32, 8>>(
				stream, profile, operands, run
			);
			break;
		case 32:
			launch_product_of<core_tile_product<float, 32, 128, 8, 16, 8>>(
				stream, profile, operands, run
			);
			break;
		case 128:
			launch_product_of<core_tile_product<float, 128, 64, 16, 8, 8>>(
				stream, profile, operands, run
			);
			break;
		default:
			throw std::logic_error(
				"slice matching: No product for the tile."
			);
		}
	}
};

template <>
struct product_shapes<double>
{
	static constexpr std::array<slice_matching_tile, 1> tiles = {{
		{ 32, 64 }
	}};

	static void launch(
		cudaStream_t stream,
		const device_profile &profile,
		const slice_matching_operands &operands,
		const slice_matching_device_run &run
	)
	{
		if (operands.tile_rows != 32)
		{
			throw std::logic_error(
				"slice matching: No product for the tile."
			);
		}
		launch_product_of<core_tile_product<double, 32, 64, 16, 8, 4>>(
			stream, profile, operands, run
		);
	}
};

template <typename T>
void launch_product(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	product_shapes<T>::launch(stream, profile, operands, run);
}

template <typename T>
void launch_fold(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	const auto reduced = [&operands] (slice_matching_group group)
	{
		return operands.reduced_counts[static_cast<int>(group)];
	};
	const auto touched = [] (
		std::int64_t first,
		std::int64_t count,
		std::int64_t reduced_count
	)
	{
		return (first + count - 1) / reduced_count - first / reduced_count + 1;
	};
	const auto kept_shifts =
		operands.counts[static_cast<int>(slice_matching_group::shifts)] /
		reduced(slice_matching_group::shifts);
	const auto kept_images = touched(
		run.first_image,
		run.image_count,
		reduced(slice_matching_group::images)
	);
	const auto element_count =
		touched(
			run.first_pairing,
			run.pairing_count,
			reduced(slice_matching_group::pairing)
		) *
		touched(
			run.first_column,
			run.column_count,
			reduced(slice_matching_group::columns)
		) *
		kept_images * kept_shifts;

	const bool reduces_slices =
		reduced(slice_matching_group::pairing) *
		reduced(slice_matching_group::columns) > 1;
	if (!reduces_slices)
	{
		fold_kernel<T>
			<<<
				count_element_blocks(profile, element_count),
				element_block_size,
				0,
				stream
			>>>(operands, run);
		REXLIB_CUDA_CHECK( cudaGetLastError() );
		return;
	}

	// A thread a slice sums its rows and a thread an element its slices, so
	// that no thread waits for the parts of each slice in turn.
	fold_rows_kernel<T>
		<<<
			count_element_blocks(
				profile,
				run.pairing_count * run.column_count * kept_images * kept_shifts
			),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
	fold_columns_kernel<T>
		<<<
			count_element_blocks(profile, element_count),
			element_block_size,
			0,
			stream
		>>>(operands, run);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
void launch_finish(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_matching_operands &operands,
	const slice_matching_device_run &run
)
{
	std::int64_t element_count = 1;
	for (int group = 0; group < 4; ++group)
	{
		element_count *=
			operands.counts[group] / operands.reduced_counts[group];
	}
	finish_kernel<T>
		<<<
			count_element_blocks(profile, element_count),
			element_block_size,
			0,
			stream
		>>>(operands, run.sums);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

template <typename T>
constexpr slice_matching_stages make_stages() noexcept
{
	return {
		&launch_shells<T>,
		&launch_uses<T>,
		&launch_mark<T>,
		&launch_phases<T>,
		&launch_power<T>,
		&launch_product<T>,
		&launch_fold<T>,
		&launch_finish<T>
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

span<const slice_matching_tile> slice_matching_launchers::get_tiles(
	numerical_type real_type
) noexcept
{
	switch (real_type)
	{
	case numerical_type::float32:
		return make_span(product_shapes<float>::tiles);
	case numerical_type::float64:
		return make_span(product_shapes<double>::tiles);
	default:
		return span<const slice_matching_tile>();
	}
}

} // namespace cuda
} // namespace rexlib
