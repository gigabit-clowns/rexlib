// SPDX-License-Identifier: GPL-3.0-only
//
// A8 WP1 spike, S3 and S3c: the deterministic owner-tile gathers.
//
// A block owns one tile of one accumulator's stored half volume. Its
// threads cull the accumulator's slices, a block's worth at a time and in
// their order, against the tile (a plane-box test widened by the window's
// reach, and the box of the slice's disc), and compact the hits into shared
// memory in order. Then:
//
// - S3: each thread owns fixed voxels of the tile, in registers, and
//   gathers every hit slice into them in order;
// - S3c: per hit slice, the threads take the columns of the tile along the
//   slice's dominant axis (xmipp's column, inside the tile), walk only the
//   slab, and add into the tile in shared memory; a barrier between slices.
//
// Each voxel is written once, by plain stores, so two runs give the same
// bits. Both gather with gather_voxel, as S2 does.

#include "spike.hpp"

namespace spike
{

namespace
{

struct tile_box
{
	int low[3];
	int high[3];
	// The other alias of the boundary layer, per axis, or 0 for none.
	bool alias[3];
	int alias_value[3];
};

// The tile of block `tile` in frequencies. Tiles are laid over the stored x
// (0 to N / 2) and over y and z shifted so that frequencies run from
// -N / 2 up.
__device__ inline tile_box get_tile(int extent, int edge, int tile)
{
	const int half = extent / 2;
	const int tiles_x = (half + 1 + edge - 1) / edge;
	const int tiles_y = (extent + edge - 1) / edge;
	const int t_x = tile % tiles_x;
	const int t_y = (tile / tiles_x) % tiles_y;
	const int t_z = tile / (tiles_x * tiles_y);
	tile_box box;
	const int origin[3] = { t_x * edge, t_y * edge - half, t_z * edge - half };
	const int top[3] = { half, extent - 1 - half, extent - 1 - half };
	for (int d = 0; d < 3; ++d)
	{
		box.low[d] = origin[d];
		box.high[d] = origin[d] + edge - 1 < top[d] ? origin[d] + edge - 1 : top[d];
	}
	const bool even = extent % 2 == 0;
	box.alias[0] = even && box.high[0] == half;
	box.alias_value[0] = -half;
	for (int d = 1; d < 3; ++d)
	{
		box.alias[d] = even && box.low[d] == -half;
		box.alias_value[d] = half;
	}
	return box;
}

template <typename T>
__device__ inline bool slice_meets_tile(const slice_geometry<T> &s, T reach, const tile_box &box)
{
	if (slice_meets_box(s, reach, box.low, box.high))
	{
		return true;
	}
	// The boundary layers also hold the other alias.
	for (int mask = 1; mask < 8; ++mask)
	{
		int low[3];
		int high[3];
		bool valid = true;
		for (int d = 0; d < 3; ++d)
		{
			if (mask & (1 << d))
			{
				valid = valid && box.alias[d];
				low[d] = box.alias_value[d];
				high[d] = box.alias_value[d];
			}
			else
			{
				low[d] = box.low[d];
				high[d] = box.high[d];
			}
		}
		if (valid && slice_meets_box(s, reach, low, high))
		{
			return true;
		}
	}
	return false;
}

// Compacts the hits of one chunk into `hits`, in thread order. Returns
// their count. warp_offsets holds Threads / 32 + 1 entries.
template <int Threads>
__device__ inline int compact_hits(bool hit, int value, int *hits, int *warp_offsets)
{
	const unsigned ballot = __ballot_sync(0xffffffffu, hit);
	const int lane = threadIdx.x & 31;
	const int warp = threadIdx.x >> 5;
	if (lane == 0)
	{
		warp_offsets[warp] = __popc(ballot);
	}
	__syncthreads();
	if (threadIdx.x == 0)
	{
		int sum = 0;
		for (int w = 0; w < Threads / 32; ++w)
		{
			const int count = warp_offsets[w];
			warp_offsets[w] = sum;
			sum += count;
		}
		warp_offsets[Threads / 32] = sum;
	}
	__syncthreads();
	if (hit)
	{
		hits[warp_offsets[warp] + __popc(ballot & ((1u << lane) - 1u))] = value;
	}
	__syncthreads();
	return warp_offsets[Threads / 32];
}

// Gathers one slice into the voxel f (in frequencies), summing both
// aliases of a boundary voxel.
template <typename T, typename Window>
__device__ inline void gather_aliases(
	const slice_geometry<T> &s,
	const Window &window,
	T reach,
	const insertion_case<T> &c,
	const T *values,
	const T *weights,
	int f_x,
	int f_y,
	int f_z,
	bool magnitude,
	T &re,
	T &im,
	T &den
)
{
	const int half = c.extent / 2;
	const bool even = c.extent % 2 == 0;
	const int count_x = even && f_x == half ? 2 : 1;
	const int count_y = even && f_y == -half ? 2 : 1;
	const int count_z = even && f_z == -half ? 2 : 1;
	for (int az = 0; az < count_z; ++az)
	{
		const int g_z = az ? half : f_z;
		for (int ay = 0; ay < count_y; ++ay)
		{
			const int g_y = ay ? half : f_y;
			for (int ax = 0; ax < count_x; ++ax)
			{
				const int g_x = ax ? -half : f_x;
				if (!near_plane(s, reach, g_x, g_y, g_z))
				{
					continue;
				}
				gather_voxel(s, window, reach, c.n, c.h, values, weights,
					g_x, g_y, g_z, magnitude, re, im, den);
			}
		}
	}
}

__device__ inline std::int64_t stored_index(int extent, int f_x, int f_y, int f_z)
{
	const std::int64_t y = f_y < 0 ? f_y + extent : f_y;
	const std::int64_t z = f_z < 0 ? f_z + extent : f_z;
	return (z * extent + y) * (extent / 2 + 1) + f_x;
}

template <typename T>
__device__ inline void write_voxel(
	const insertion_case<T> &c,
	T *numerator,
	T *denominator,
	int f_x,
	int f_y,
	int f_z,
	T re,
	T im,
	T den
)
{
	const std::int64_t index = stored_index(c.extent, f_x, f_y, f_z);
	T p_re;
	T p_im;
	voxel_phase<T>(c.extent, f_x, f_y, f_z, p_re, p_im);
	numerator[2 * index] += p_re * re - p_im * im;
	numerator[2 * index + 1] += p_re * im + p_im * re;
	denominator[index] += den;
}

// ---------------------------------------------------------------------------
// S3: voxels in registers.

template <int Kind, typename T, int Edge, int Threads, bool Magnitude>
__global__ void __launch_bounds__(Threads) tile_kernel(const insertion_case<T> c)
{
	constexpr int voxels = Edge * Edge * Edge / Threads;
	__shared__ int hits[Threads];
	__shared__ int warp_offsets[Threads / 32 + 1];
	extern __shared__ unsigned char shared_bytes[];
	T *table = reinterpret_cast<T *>(shared_bytes);
	if (Kind == window_kaiser_bessel)
	{
		for (int i = threadIdx.x; i < c.window.step_count + 3; i += Threads)
		{
			table[i] = c.window.table[i];
		}
		__syncthreads();
	}
	const auto window = window_of<Kind, T>::make(c.window, table);
	const T reach = c.window.reach;
	const int accumulator = blockIdx.y;
	const tile_box box = get_tile(c.extent, Edge, blockIdx.x);

	T re[voxels];
	T im[voxels];
	T den[voxels];
	int f[voxels][3];
	bool inside[voxels];
#pragma unroll
	for (int j = 0; j < voxels; ++j)
	{
		const int local = threadIdx.x + j * Threads;
		f[j][0] = box.low[0] + local % Edge;
		f[j][1] = box.low[1] + (local / Edge) % Edge;
		f[j][2] = box.low[2] + local / (Edge * Edge);
		inside[j] = f[j][0] <= box.high[0] && f[j][1] <= box.high[1] && f[j][2] <= box.high[2];
		re[j] = T(0);
		im[j] = T(0);
		den[j] = T(0);
	}

	const slice_geometry<T> *geometry = c.geometry + accumulator * c.slices;
	for (int start = 0; start < c.slices; start += Threads)
	{
		const int b = start + static_cast<int>(threadIdx.x);
		bool hit = false;
		if (b < c.slices)
		{
			const slice_geometry<T> s = geometry[b];
			hit = s.active && slice_meets_tile(s, reach, box);
		}
		const int count = compact_hits<Threads>(hit, b, hits, warp_offsets);
		for (int i = 0; i < count; ++i)
		{
			const int slice = accumulator * c.slices + hits[i];
			const slice_geometry<T> s = c.geometry[slice];
			const std::int64_t base = static_cast<std::int64_t>(slice) * c.n * c.h;
#pragma unroll
			for (int j = 0; j < voxels; ++j)
			{
				if (inside[j])
				{
					gather_aliases(s, window, reach, c, c.values + 2 * base, c.weights + base,
						f[j][0], f[j][1], f[j][2], Magnitude, re[j], im[j], den[j]);
				}
			}
		}
		__syncthreads();
	}

	T *numerator = c.numerator + 2 * accumulator * volume_size(c.extent);
	T *denominator = c.denominator + accumulator * volume_size(c.extent);
#pragma unroll
	for (int j = 0; j < voxels; ++j)
	{
		if (!inside[j])
		{
			continue;
		}
		if (Magnitude)
		{
			const std::int64_t index = stored_index(c.extent, f[j][0], f[j][1], f[j][2]);
			numerator[2 * index] += re[j];
			denominator[index] += den[j];
		}
		else
		{
			write_voxel(c, numerator, denominator, f[j][0], f[j][1], f[j][2], re[j], im[j], den[j]);
		}
	}
}

// ---------------------------------------------------------------------------
// S3c: the tile in shared memory, columns along each slice's dominant axis.

template <int Kind, typename T, int Edge, int Threads>
__global__ void __launch_bounds__(Threads) tile_column_kernel(const insertion_case<T> c)
{
	constexpr int tile_voxels = Edge * Edge * Edge;
	constexpr int columns = Edge * Edge;
	constexpr int parts = Threads / columns > 0 ? Threads / columns : 1;
	__shared__ int hits[Threads];
	__shared__ int warp_offsets[Threads / 32 + 1];
	extern __shared__ unsigned char shared_bytes[];
	T *sums = reinterpret_cast<T *>(shared_bytes); // re, im, den per voxel
	for (int i = threadIdx.x; i < 3 * tile_voxels; i += Threads)
	{
		sums[i] = T(0);
	}
	const auto window = window_of<Kind, T>::make(c.window, c.window.table);
	const T reach = c.window.reach;
	const int accumulator = blockIdx.y;
	const tile_box box = get_tile(c.extent, Edge, blockIdx.x);
	const bool boundary = box.alias[0] || box.alias[1] || box.alias[2];
	__syncthreads();

	const slice_geometry<T> *geometry = c.geometry + accumulator * c.slices;
	for (int start = 0; start < c.slices; start += Threads)
	{
		const int b = start + static_cast<int>(threadIdx.x);
		bool hit = false;
		if (b < c.slices)
		{
			const slice_geometry<T> s = geometry[b];
			hit = s.active && slice_meets_tile(s, reach, box);
		}
		const int count = compact_hits<Threads>(hit, b, hits, warp_offsets);
		for (int i = 0; i < count; ++i)
		{
			const int slice = accumulator * c.slices + hits[i];
			const slice_geometry<T> s = c.geometry[slice];
			const std::int64_t base = static_cast<std::int64_t>(slice) * c.n * c.h;
			const int axis_d = s.dominant;
			const int axis_u = axis_d == 0 ? 1 : 0;
			const int axis_v = axis_d == 2 ? 1 : 2;
			for (int item = threadIdx.x; item < columns * parts; item += Threads)
			{
				const int column = item % columns;
				const int part = item / columns;
				int g[3];
				g[axis_u] = box.low[axis_u] + column % Edge;
				g[axis_v] = box.low[axis_v] + column / Edge;
				if (g[axis_u] > box.high[axis_u] || g[axis_v] > box.high[axis_v])
				{
					continue;
				}
				int begin = box.low[axis_d];
				int end = box.high[axis_d];
				if (!boundary)
				{
					// The slab of the column, within the tile.
					const T nu_d = s.nu[axis_d];
					const T center = -(s.nu[axis_u] * T(g[axis_u]) + s.nu[axis_v] * T(g[axis_v])) / nu_d;
					const T thickness = s.nu_reach * reach / (nu_d < T(0) ? -nu_d : nu_d);
					const int slab_begin = static_cast<int>(ceil(center - thickness));
					const int slab_end = static_cast<int>(floor(center + thickness));
					begin = slab_begin > begin ? slab_begin : begin;
					end = slab_end < end ? slab_end : end;
				}
				if (begin > end)
				{
					continue;
				}
				const int length = (end - begin + parts) / parts;
				const int part_begin = begin + part * length;
				const int part_end = part_begin + length - 1 < end ? part_begin + length - 1 : end;
				for (int f_d = part_begin; f_d <= part_end; ++f_d)
				{
					g[axis_d] = f_d;
					T re = T(0);
					T im = T(0);
					T den = T(0);
					gather_aliases(s, window, reach, c, c.values + 2 * base, c.weights + base,
						g[0], g[1], g[2], false, re, im, den);
					const int local = (g[0] - box.low[0])
						+ Edge * ((g[1] - box.low[1]) + Edge * (g[2] - box.low[2]));
					sums[3 * local] += re;
					sums[3 * local + 1] += im;
					sums[3 * local + 2] += den;
				}
			}
			__syncthreads();
		}
		__syncthreads();
	}

	T *numerator = c.numerator + 2 * accumulator * volume_size(c.extent);
	T *denominator = c.denominator + accumulator * volume_size(c.extent);
	for (int local = threadIdx.x; local < tile_voxels; local += Threads)
	{
		const int f_x = box.low[0] + local % Edge;
		const int f_y = box.low[1] + (local / Edge) % Edge;
		const int f_z = box.low[2] + local / (Edge * Edge);
		if (f_x > box.high[0] || f_y > box.high[1] || f_z > box.high[2])
		{
			continue;
		}
		write_voxel(c, numerator, denominator, f_x, f_y, f_z,
			sums[3 * local], sums[3 * local + 1], sums[3 * local + 2]);
	}
}

int count_tiles(int extent, int edge)
{
	const int tiles_x = (extent / 2 + 1 + edge - 1) / edge;
	const int tiles_y = (extent + edge - 1) / edge;
	return tiles_x * tiles_y * tiles_y;
}

template <typename T, int Edge, int Threads>
bool launch_tile(const insertion_case<T> &c, cudaStream_t stream)
{
	const dim3 grid(count_tiles(c.extent, Edge), c.accumulators);
	const std::size_t shared = c.kind == window_kaiser_bessel
		? sizeof(T) * (c.window.step_count + 3) : 0;
	switch (c.kind)
	{
	case window_box:
		if (c.magnitude)
			tile_kernel<window_box, T, Edge, Threads, true><<<grid, Threads, 0, stream>>>(c);
		else
			tile_kernel<window_box, T, Edge, Threads, false><<<grid, Threads, 0, stream>>>(c);
		break;
	case window_linear:
		if (c.magnitude)
			tile_kernel<window_linear, T, Edge, Threads, true><<<grid, Threads, 0, stream>>>(c);
		else
			tile_kernel<window_linear, T, Edge, Threads, false><<<grid, Threads, 0, stream>>>(c);
		break;
	default:
		if (c.magnitude)
			tile_kernel<window_kaiser_bessel, T, Edge, Threads, true><<<grid, Threads, shared, stream>>>(c);
		else
			tile_kernel<window_kaiser_bessel, T, Edge, Threads, false><<<grid, Threads, shared, stream>>>(c);
		break;
	}
	SPIKE_CHECK(cudaGetLastError());
	return true;
}

template <int Kind, typename T, int Edge, int Threads>
bool launch_tile_column_with(const insertion_case<T> &c, cudaStream_t stream)
{
	const std::size_t shared = sizeof(T) * 3 * Edge * Edge * Edge;
	auto kernel = tile_column_kernel<Kind, T, Edge, Threads>;
	int device = 0;
	SPIKE_CHECK(cudaGetDevice(&device));
	int limit = 0;
	SPIKE_CHECK(cudaDeviceGetAttribute(&limit, cudaDevAttrMaxSharedMemoryPerBlockOptin, device));
	const std::size_t fixed = sizeof(int) * (Threads + Threads / 32 + 1);
	if (shared + fixed > static_cast<std::size_t>(limit))
	{
		return false;
	}
	SPIKE_CHECK(cudaFuncSetAttribute(
		kernel, cudaFuncAttributeMaxDynamicSharedMemorySize, static_cast<int>(shared)
	));
	const dim3 grid(count_tiles(c.extent, Edge), c.accumulators);
	kernel<<<grid, Threads, shared, stream>>>(c);
	SPIKE_CHECK(cudaGetLastError());
	return true;
}

template <typename T, int Edge, int Threads>
bool launch_tile_column(const insertion_case<T> &c, cudaStream_t stream)
{
	switch (c.kind)
	{
	case window_box:
		return launch_tile_column_with<window_box, T, Edge, Threads>(c, stream);
	case window_linear:
		return launch_tile_column_with<window_linear, T, Edge, Threads>(c, stream);
	default:
		return launch_tile_column_with<window_kaiser_bessel, T, Edge, Threads>(c, stream);
	}
}

} // namespace

template <typename T>
bool launch_s3(const insertion_case<T> &c, cudaStream_t stream)
{
	if (c.tile == 8 && c.threads == 128)
		return launch_tile<T, 8, 128>(c, stream);
	if (c.tile == 8 && c.threads == 256)
		return launch_tile<T, 8, 256>(c, stream);
	if (c.tile == 16 && c.threads == 256)
		return launch_tile<T, 16, 256>(c, stream);
	return false;
}

template <typename T>
bool launch_s3c(const insertion_case<T> &c, cudaStream_t stream)
{
	if (c.tile == 8 && c.threads == 128)
		return launch_tile_column<T, 8, 128>(c, stream);
	if (c.tile == 8 && c.threads == 256)
		return launch_tile_column<T, 8, 256>(c, stream);
	if (c.tile == 16 && c.threads == 256)
		return launch_tile_column<T, 16, 256>(c, stream);
	return false;
}

template bool launch_s3<float>(const insertion_case<float> &, cudaStream_t);
template bool launch_s3<double>(const insertion_case<double> &, cudaStream_t);
template bool launch_s3c<float>(const insertion_case<float> &, cudaStream_t);
template bool launch_s3c<double>(const insertion_case<double> &, cudaStream_t);

} // namespace spike
