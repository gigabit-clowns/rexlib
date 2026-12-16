// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_geometry.hpp"
#include "slice_insertion_launchers.hpp"
#include "slice_voxel_gather.hpp"

#include "../../../hardware/device_profile.hpp"
#include "../../../hardware/error.hpp"

#include <rexlib/backends/portable/em/parameters/gridding_window/box_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/parameters/gridding_window/triangle_window.hpp> // editorconfig-checker-disable-line
#include <rexlib/backends/portable/em/programs/projection/stored_voxel.hpp> // editorconfig-checker-disable-line

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The voxels of a tile, two a thread.
constexpr std::int32_t tile_voxels =
	insertion_tile_edge * insertion_tile_edge * insertion_tile_edge;
constexpr std::int32_t voxels_per_thread = tile_voxels / insertion_block_size;

/// The most blocks along y of a grid.
constexpr std::int64_t max_grid_y = 65535;

/**
 * @brief The portable window of a profile.
 */
template <typename T, em::gridding_profile Profile>
struct window_of;

template <typename T>
struct window_of<T, em::gridding_profile::box>
{
	__device__ static portable::box_window make(
		const slice_insertion_window&
	) noexcept
	{
		return portable::box_window();
	}
};

template <typename T>
struct window_of<T, em::gridding_profile::triangle>
{
	__device__ static portable::triangle_window make(
		const slice_insertion_window&
	) noexcept
	{
		return portable::triangle_window();
	}
};

template <typename T>
struct window_of<T, em::gridding_profile::kaiser_bessel>
{
	__device__ static portable::kaiser_bessel_window<T> make(
		const slice_insertion_window &window
	) noexcept
	{
		return portable::kaiser_bessel_window<T>(
			static_cast<const T*>(window.table),
			window.step_count,
			static_cast<T>(window.scale),
			static_cast<T>(window.half_width),
			window.tap_count
		);
	}
};

/**
 * @brief The frequencies of a range of stored indices along an axis: one
 * interval, or two where the range holds frequencies of both signs.
 *
 * @return int The number of intervals.
 */
__device__ inline int find_intervals(
	std::int32_t first,
	std::int32_t last,
	std::int32_t extent,
	bool x_axis,
	std::int32_t *low,
	std::int32_t *high
) noexcept
{
	const auto half = extent / 2;
	if (x_axis)
	{
		low[0] = first;
		high[0] = last;
		if (extent % 2 == 0 && last == half)
		{
			low[1] = -half;
			high[1] = -half;
			return 2;
		}
		return 1;
	}
	int count = 0;
	if (first <= half)
	{
		low[count] = first;
		high[count] = last < half ? last : half;
		++count;
	}
	if (last >= extent - half)
	{
		low[count] = (first > extent - half ? first : extent - half) - extent;
		high[count] = last - extent;
		++count;
	}
	return count;
}

/**
 * @brief exp(-2 pi i m / N) in T.
 */
__device__ inline void turn(float fraction, float &real, float &imaginary)
{
	sincospif(-2.0f * fraction, &imaginary, &real);
}

__device__ inline void turn(double fraction, double &real, double &imaginary)
{
	sincospi(-2.0 * fraction, &imaginary, &real);
}

/**
 * @brief Whether two cores of a volume step alike along its three axes.
 */
__device__ inline bool same_strides(
	const device_core &left,
	const device_core &right
) noexcept
{
	return left.get_stride(0) == right.get_stride(0) &&
		left.get_stride(1) == right.get_stride(1) &&
		left.get_stride(2) == right.get_stride(2);
}

/**
 * @brief Gather the prepared slices of a run into a tile of the stored
 * half of each accumulator, a block per (tile, accumulator pair).
 *
 * Each thread owns two voxels and starts them from the accumulators, or
 * from the outputs after the first run. The block culls the run's slices
 * of its pair against the tile, 256 at a time, and keeps the hits in
 * their order. For each hit, a thread sums the slice's terms at each of
 * its voxels and their aliases from 0, and adds them times the volume's
 * phase. So every voxel adds its slices in order, whatever the runs.
 * A thread reads its voxels at the tile's first hit; a tile that no
 * slice meets neither reads nor writes when its voxels start from where
 * they are stored, which is the case after the first run and in place.
 */
template <typename T, em::gridding_profile Profile, bool Even>
__global__ void __launch_bounds__(insertion_block_size)
gather_tiles_kernel(
	const slice_insertion_operands operands,
	const slice_insertion_run run,
	const slice_insertion_window window_arguments,
	const bool from_accumulators,
	const std::int64_t first_run_kept
)
{
	__shared__ std::int32_t hits[insertion_block_size];
	__shared__ std::int32_t warp_counts[insertion_block_size / 32];

	const auto extent = operands.volume_extent;
	const auto half = extent / 2;
	const auto stored_x = half + 1;
	const auto tiles_x = (stored_x + insertion_tile_edge - 1) /
		insertion_tile_edge;
	const auto tiles_y = (extent + insertion_tile_edge - 1) /
		insertion_tile_edge;
	const auto tile = static_cast<std::int64_t>(blockIdx.x);
	const auto origin_x = static_cast<std::int32_t>(tile % tiles_x) *
		insertion_tile_edge;
	const auto origin_y = static_cast<std::int32_t>(tile / tiles_x % tiles_y) *
		insertion_tile_edge;
	const auto origin_z = static_cast<std::int32_t>(tile / tiles_x / tiles_y) *
		insertion_tile_edge;
	const auto run_kept = first_run_kept + blockIdx.y;
	const auto kept = run.first_kept + run_kept;
	const auto input_count = static_cast<std::int64_t>(operands.input_count);
	const auto *kept_row =
		operands.offsets + operands.kept_start + kept * (input_count + 2);

	const auto window = window_of<T, Profile>::make(window_arguments);
	const auto layout = make_slice_insertion_scratch(
		operands.slice_extent,
		run.kept_count * run.slice_count,
		sizeof(T),
		sizeof(slice_insertion_geometry<T>)
	);
	using geometry_type = slice_insertion_geometry<T>;
	const auto *geometries = reinterpret_cast<const geometry_type*>(
		run.scratch + layout.geometries
	);
	const auto first_entry = run_kept * run.slice_count;

	// Where the voxels start from: the accumulators, or the outputs after
	// the first run.
	const auto source = [&](int output)
	{
		return from_accumulators
			? operands.inputs[output] + kept_row[output]
			: operands.outputs[output] + kept_row[input_count + output];
	};
	const auto source_core = [&](int output) -> const device_core&
	{
		return from_accumulators
			? operands.input_cores[output]
			: operands.output_cores[output];
	};

	// The voxels of the thread.
	std::int32_t x[voxels_per_thread];
	std::int32_t y[voxels_per_thread];
	std::int32_t z[voxels_per_thread];
	bool present[voxels_per_thread];
	T real[voxels_per_thread];
	T imaginary[voxels_per_thread];
	T denominator[voxels_per_thread];
	T phase_real[voxels_per_thread];
	T phase_imaginary[voxels_per_thread];
#pragma unroll
	for (int j = 0; j < voxels_per_thread; ++j)
	{
		const auto voxel = static_cast<std::int32_t>(threadIdx.x) +
			j * insertion_block_size;
		x[j] = origin_x + voxel % insertion_tile_edge;
		y[j] = origin_y + voxel / insertion_tile_edge % insertion_tile_edge;
		z[j] = origin_z + voxel / (insertion_tile_edge * insertion_tile_edge);
		present[j] = x[j] < stored_x && y[j] < extent && z[j] < extent;
		real[j] = T(0);
		imaginary[j] = T(0);
		denominator[j] = T(0);
		// exp(-2 pi i g . C / N), C = N / 2 along every axis.
		const auto sum = static_cast<std::int64_t>(x[j]) + y[j] + z[j];
		if (Even)
		{
			phase_real[j] = sum % 2 == 0 ? T(1) : T(-1);
			phase_imaginary[j] = T(0);
		}
		else
		{
			const auto turns = static_cast<std::int64_t>(half) * sum % extent;
			turn(
				static_cast<T>(turns) / static_cast<T>(extent),
				phase_real[j],
				phase_imaginary[j]
			);
		}
	}

	// The voxels are read at the first hit. A tile that no slice meets
	// reads and writes nothing when it would write back what it read.
	bool loaded = false;
	const auto load = [&]()
	{
		const char *numerator_in = source(0);
		const char *denominator_in = source(1);
		const auto &numerator_in_core = source_core(0);
		const auto &denominator_in_core = source_core(1);
#pragma unroll
		for (int j = 0; j < voxels_per_thread; ++j)
		{
			if (!present[j])
			{
				continue;
			}
			const auto *numerator = reinterpret_cast<const T*>(
				numerator_in +
				z[j] * numerator_in_core.get_stride(0) +
				y[j] * numerator_in_core.get_stride(1) +
				x[j] * numerator_in_core.get_stride(2)
			);
			real[j] = numerator[0];
			imaginary[j] = numerator[1];
			denominator[j] = *reinterpret_cast<const T*>(
				denominator_in +
				z[j] * denominator_in_core.get_stride(0) +
				y[j] * denominator_in_core.get_stride(1) +
				x[j] * denominator_in_core.get_stride(2)
			);
		}
		loaded = true;
	};

	// The frequencies the tile holds, along each axis.
	std::int32_t low[3][2];
	std::int32_t high[3][2];
	const std::int32_t origins[3] = { origin_x, origin_y, origin_z };
	const std::int32_t ends[3] = { stored_x, extent, extent };
	int counts[3];
#pragma unroll
	for (int d = 0; d < 3; ++d)
	{
		const auto last = origins[d] + insertion_tile_edge - 1 < ends[d] - 1
			? origins[d] + insertion_tile_edge - 1
			: ends[d] - 1;
		counts[d] = find_intervals(
			origins[d], last, extent, d == 0, low[d], high[d]
		);
	}

	const auto lane = static_cast<std::int32_t>(threadIdx.x) % 32;
	const auto warp = static_cast<std::int32_t>(threadIdx.x) / 32;
	for (std::int64_t first = 0; first < run.slice_count;
		first += insertion_block_size)
	{
		const auto slice = first + threadIdx.x;
		bool hit = false;
		if (slice < run.slice_count)
		{
			const auto &geometry = geometries[first_entry + slice];
			// Unrolled, so that the intervals stay in registers.
#pragma unroll
			for (int a = 0; a < 2; ++a)
			{
#pragma unroll
				for (int b = 0; b < 2; ++b)
				{
#pragma unroll
					for (int c = 0; c < 2; ++c)
					{
						if (
							hit || a >= counts[0] || b >= counts[1] ||
							c >= counts[2]
						)
						{
							continue;
						}
						const std::int32_t box_low[3] = {
							low[0][a], low[1][b], low[2][c]
						};
						const std::int32_t box_high[3] = {
							high[0][a], high[1][b], high[2][c]
						};
						hit = slice_meets_box(geometry, box_low, box_high);
					}
				}
			}
		}

		// The hits, kept in the order of the slices.
		const auto mask = __ballot_sync(0xffffffffu, hit);
		if (lane == 0)
		{
			warp_counts[warp] = __popc(mask);
		}
		__syncthreads();
		std::int32_t position = __popc(mask & ((1u << lane) - 1u));
		std::int32_t total = 0;
		for (int w = 0; w < insertion_block_size / 32; ++w)
		{
			position += w < warp ? warp_counts[w] : 0;
			total += warp_counts[w];
		}
		if (hit)
		{
			hits[position] = static_cast<std::int32_t>(slice - first);
		}
		__syncthreads();

		if (total > 0 && !loaded)
		{
			load();
		}
		for (std::int32_t i = 0; i < total; ++i)
		{
			const auto entry = first_entry + first + hits[i];
			const auto &geometry = geometries[entry];
			const prepared_slice_view<T> view{
				reinterpret_cast<const T*>(run.scratch + layout.values) +
					2 * entry * layout.slice_size,
				reinterpret_cast<const T*>(run.scratch + layout.weights) +
					entry * layout.slice_size,
				reinterpret_cast<const T*>(run.scratch + layout.row_bases) +
					entry * 3 * operands.slice_extent,
				reinterpret_cast<const std::uint8_t*>(
					run.scratch + layout.shells
				) + entry * layout.shell_stride,
				operands.slice_extent
			};
#pragma unroll
			for (int j = 0; j < voxels_per_thread; ++j)
			{
				if (!present[j])
				{
					continue;
				}
				const auto aliases =
					portable::find_voxel_aliases(extent, x[j], y[j], z[j]);
				T sum_real = T(0);
				T sum_imaginary = T(0);
				T sum_denominator = T(0);
				// Unrolled to the 2 frequencies an axis may have, so that
				// the aliases stay in registers.
#pragma unroll
				for (int a = 0; a < 2; ++a)
				{
#pragma unroll
					for (int b = 0; b < 2; ++b)
					{
#pragma unroll
						for (int c = 0; c < 2; ++c)
						{
							if (
								a >= aliases.z_count ||
								b >= aliases.y_count ||
								c >= aliases.x_count
							)
							{
								continue;
							}
							gather_slice_voxel(
								geometry,
								view,
								window,
								unfused_placement(),
								aliases.x[c],
								aliases.y[b],
								aliases.z[a],
								sum_real,
								sum_imaginary,
								sum_denominator
							);
						}
					}
				}
				real[j] += phase_real[j] * sum_real -
					phase_imaginary[j] * sum_imaginary;
				imaginary[j] += phase_real[j] * sum_imaginary +
					phase_imaginary[j] * sum_real;
				denominator[j] += sum_denominator;
			}
		}
		__syncthreads();
	}

	char *numerator_out = operands.outputs[0] + kept_row[input_count];
	char *denominator_out = operands.outputs[1] + kept_row[input_count + 1];
	const auto &numerator_core = operands.output_cores[0];
	const auto &denominator_core = operands.output_cores[1];
	if (!loaded)
	{
		if (
			source(0) == numerator_out &&
			source(1) == denominator_out &&
			same_strides(source_core(0), numerator_core) &&
			same_strides(source_core(1), denominator_core)
		)
		{
			return;
		}
		load();
	}
#pragma unroll
	for (int j = 0; j < voxels_per_thread; ++j)
	{
		if (!present[j])
		{
			continue;
		}
		auto *numerator = reinterpret_cast<T*>(
			numerator_out +
			z[j] * numerator_core.get_stride(0) +
			y[j] * numerator_core.get_stride(1) +
			x[j] * numerator_core.get_stride(2)
		);
		numerator[0] = real[j];
		numerator[1] = imaginary[j];
		*reinterpret_cast<T*>(
			denominator_out +
			z[j] * denominator_core.get_stride(0) +
			y[j] * denominator_core.get_stride(1) +
			x[j] * denominator_core.get_stride(2)
		) = denominator[j];
	}
}

/**
 * @brief Launch the gather of a run, a launch per chunk of 65535
 * accumulator pairs.
 */
template <typename T, em::gridding_profile Profile, bool Even>
void launch_gather(
	cudaStream_t stream,
	const device_profile &profile,
	const slice_insertion_operands &operands,
	const slice_insertion_run &run,
	const slice_insertion_window &window,
	bool from_accumulators
)
{
	const std::int64_t extent = operands.volume_extent;
	const auto tiles =
		((extent / 2 + 1 + insertion_tile_edge - 1) / insertion_tile_edge) *
		((extent + insertion_tile_edge - 1) / insertion_tile_edge) *
		((extent + insertion_tile_edge - 1) / insertion_tile_edge);
	if (tiles == 0 || run.kept_count == 0)
	{
		return;
	}
	if (tiles > static_cast<std::int64_t>(profile.get_max_grid_size()))
	{
		throw std::invalid_argument(
			"slice_insertion_gather: The volume has more tiles than the "
			"device takes in a grid."
		);
	}
	for (std::int64_t first = 0; first < run.kept_count; first += max_grid_y)
	{
		const auto count = std::min(max_grid_y, run.kept_count - first);
		gather_tiles_kernel<T, Profile, Even>
			<<<
				dim3(
					static_cast<unsigned>(tiles),
					static_cast<unsigned>(count)
				),
				insertion_block_size,
				0,
				stream
			>>>(operands, run, window, from_accumulators, first);
		REXLIB_CUDA_CHECK( cudaGetLastError() );
	}
}

/**
 * @brief The gathers of a real type, by window and parity.
 */
template <typename T>
slice_insertion_gather_launcher find_gather(
	em::gridding_profile profile,
	bool even
) noexcept
{
	switch (profile)
	{
	case em::gridding_profile::box:
		return even
			? &launch_gather<T, em::gridding_profile::box, true>
			: &launch_gather<T, em::gridding_profile::box, false>;
	case em::gridding_profile::triangle:
		return even
			? &launch_gather<T, em::gridding_profile::triangle, true>
			: &launch_gather<T, em::gridding_profile::triangle, false>;
	case em::gridding_profile::kaiser_bessel:
		return even
			? &launch_gather<T, em::gridding_profile::kaiser_bessel, true>
			: &launch_gather<T, em::gridding_profile::kaiser_bessel, false>;
	default:
		return nullptr;
	}
}

} // anonymous namespace

slice_insertion_gather_launcher slice_insertion_gather_launchers::find(
	em::gridding_profile profile,
	numerical_type real_type,
	bool even
) noexcept
{
	switch (real_type)
	{
	case numerical_type::float32:
		return find_gather<float>(profile, even);
	case numerical_type::float64:
		return find_gather<double>(profile, even);
	default:
		return nullptr;
	}
}

std::size_t slice_insertion_gather_launchers::get_geometry_size(
	numerical_type real_type
) noexcept
{
	return real_type == numerical_type::float64
		? sizeof(slice_insertion_geometry<double>)
		: sizeof(slice_insertion_geometry<float>);
}

} // namespace cuda
} // namespace rexlib
