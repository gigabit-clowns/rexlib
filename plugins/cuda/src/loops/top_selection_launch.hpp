// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "elementwise_launch.hpp"
#include "flat_layout.hpp"
#include "reduction_launch.hpp"
#include "top_selection_pass.hpp"

#include "../config.hpp"
#include "../hardware/error.hpp"
#include "../numerical/load_store.hpp"

#include <rexlib/backends/portable/programs/sorting/ranks_before.hpp>

#include <cub/block/block_merge_sort.cuh>
#include <cub/warp/warp_merge_sort.cuh>
#include <cub/device/device_merge_sort.cuh>

#include <array>
#include <cstddef>
#include <cstdint>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief An element a block holds while it selects: its value, in storage
 * type, and its position along the line.
 *
 * An empty slot has a negative position and ranks after every element.
 *
 * @tparam T The storage type of the values.
 */
template <typename T>
struct top_selection_entry
{
	/// The value, as the source holds it.
	T value;

	/// The position along the line, negative for an empty slot.
	std::int64_t position;
};

/**
 * @brief An element of a selection by sorting: its line within the launch,
 * its position along the line and its value, in storage type.
 *
 * @tparam T The storage type of the values.
 */
template <typename T>
struct top_selection_sort_entry
{
	/// The line within the launch.
	std::uint64_t line;

	/// The position along the line.
	std::int64_t position;

	union
	{
		/// The value, as the source holds it.
		T value;

		/// The bytes of the value and of the padding after it, zeroed
		/// before the value is written: the sort copies an entry whole.
		std::uint64_t slot;
	};
};

/**
 * @brief Ranks the entries of a block, empty slots last, for CUB.
 *
 * @tparam Order The order of the selection.
 */
template <typename Order>
struct top_selection_entry_ranks_before
{
	Order order;

	template <typename T>
	__device__ bool operator()(
		const top_selection_entry<T> &x,
		const top_selection_entry<T> &y
	) const noexcept
	{
		if (x.position < 0)
		{
			return false;
		}
		if (y.position < 0)
		{
			return true;
		}
		return portable::ranks_before(
			order,
			load(&x.value),
			x.position,
			load(&y.value),
			y.position
		);
	}
};

/**
 * @brief Ranks the entries of a selection by sorting by line, then as the
 * selection ranks them, for CUB.
 *
 * @tparam Order The order of the selection.
 */
template <typename Order>
struct top_selection_sort_entry_ranks_before
{
	Order order;

	template <typename T>
	__device__ bool operator()(
		const top_selection_sort_entry<T> &x,
		const top_selection_sort_entry<T> &y
	) const noexcept
	{
		if (x.line != y.line)
		{
			return x.line < y.line;
		}
		return portable::ranks_before(
			order,
			load(&x.value),
			x.position,
			load(&y.value),
			y.position
		);
	}
};

/**
 * @brief The candidates of a line that are elements of the source: the
 * candidate at i is the element at position i along the axis.
 *
 * @tparam T The storage type of the source.
 */
template <typename T>
class top_selection_source_candidates
{
public:
	__device__ top_selection_source_candidates(
		const top_selection_memory &memory,
		const std::array<std::int64_t, 3> &offsets,
		const std::array<std::int64_t, 3> &axis_strides,
		const top_selection_pass& /*pass*/,
		std::uint64_t /*line*/
	) noexcept
		: m_source(static_cast<const char*>(memory.source) + offsets[2])
		, m_stride(axis_strides[2])
	{
	}

	__device__ top_selection_entry<T> get(std::uint64_t index) const noexcept
	{
		top_selection_entry<T> result;
		result.value = *reinterpret_cast<const T*>(
			m_source + static_cast<std::int64_t>(index) * m_stride
		);
		result.position = static_cast<std::int64_t>(index);
		return result;
	}

private:
	const char *m_source;
	std::int64_t m_stride;
};

/**
 * @brief The candidates of a line that the previous pass kept, in the runs
 * of a pair of scratch arrays, line after line.
 *
 * @tparam T The storage type of the source.
 */
template <typename T>
class top_selection_run_candidates
{
public:
	__device__ top_selection_run_candidates(
		const top_selection_memory &memory,
		const std::array<std::int64_t, 3>& /*offsets*/,
		const std::array<std::int64_t, 3>& /*axis_strides*/,
		const top_selection_pass &pass,
		std::uint64_t line
	) noexcept
		: m_values(
			static_cast<const T*>(memory.run_values[pass.read_buffer]) +
				line * pass.length
		)
		, m_positions(
			memory.run_positions[pass.read_buffer] + line * pass.length
		)
	{
	}

	__device__ top_selection_entry<T> get(std::uint64_t index) const noexcept
	{
		top_selection_entry<T> result;
		result.value = m_values[index];
		result.position = m_positions[index];
		return result;
	}

private:
	const T *m_values;
	const std::int64_t *m_positions;
};

/**
 * @brief Select each line whole, one warp a line, sorting it in
 * registers.
 *
 * Each lane holds the elements of the line a warp apart, and empty slots
 * past its end, which rank last; `cub::WarpMergeSort` sorts them, and the
 * lanes holding the first k write them out.
 *
 * @tparam Order The order of the selection.
 * @tparam T The storage type of the source and of the values.
 * @tparam Items The slots of each lane: a warp sorts 32 times as many, at
 * least the length of a line.
 */
template <typename Order, typename T, unsigned Items>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
top_selection_warp_kernel(
	Order order,
	top_selection_pass pass,
	flat_layout<3> lines,
	std::array<std::int64_t, 3> axis_strides,
	top_selection_memory memory
)
{
	constexpr unsigned warp_size = 32;
	constexpr unsigned warps = REXLIB_CUDA_BLOCK_SIZE / warp_size;
	constexpr unsigned items = Items;
	static_assert(
		REXLIB_CUDA_BLOCK_SIZE % warp_size == 0,
		"A block must hold whole warps."
	);

	using entry_type = top_selection_entry<T>;
	using sort_type = cub::WarpMergeSort<entry_type, items, warp_size>;
	__shared__ typename sort_type::TempStorage storage[warps];

	const unsigned warp = threadIdx.x / warp_size;
	const unsigned lane = threadIdx.x % warp_size;
	const std::uint64_t step = std::uint64_t(gridDim.x) * warps;
	for (auto line = std::uint64_t(blockIdx.x) * warps + warp;
		line < pass.line_count; line += step)
	{
		const auto offsets = locate(lines, line);
		const top_selection_source_candidates<T> candidates(
			memory,
			offsets,
			axis_strides,
			pass,
			line
		);

		entry_type keys[items];
		for (unsigned item = 0; item < items; ++item)
		{
			const std::uint64_t index = item * warp_size + lane;
			if (index < pass.length)
			{
				keys[item] = candidates.get(index);
			}
			else
			{
				keys[item].value = T();
				keys[item].position = -1;
			}
		}

		sort_type(storage[warp]).Sort(
			keys,
			top_selection_entry_ranks_before<Order>{ order }
		);

		auto *const values = static_cast<char*>(memory.values) + offsets[0];
		auto *const indices = static_cast<char*>(memory.indices) + offsets[1];
		for (unsigned item = 0; item < items; ++item)
		{
			const std::uint64_t rank = lane * items + item;
			if (rank < pass.kept)
			{
				const auto step_bytes = static_cast<std::int64_t>(rank);
				*reinterpret_cast<T*>(values + step_bytes * axis_strides[0]) =
					keys[item].value;
				*reinterpret_cast<std::int64_t*>(
					indices + step_bytes * axis_strides[1]
				) = keys[item].position;
			}
		}
		__syncwarp();
	}
}

/**
 * @brief The shared memory of a block that selects.
 *
 * The entries it holds, the elements it keeps first and then those waiting
 * to be merged, share their memory with the temporary storage of the sort
 * that merges them.
 *
 * @tparam T The storage type of the values.
 * @tparam Capacity The entries it holds, a multiple of
 * REXLIB_CUDA_BLOCK_SIZE.
 */
template <typename T, unsigned Capacity>
struct top_selection_block_storage
{
	static constexpr unsigned capacity = Capacity;
	static constexpr unsigned items = capacity / REXLIB_CUDA_BLOCK_SIZE;
	static_assert(
		capacity % REXLIB_CUDA_BLOCK_SIZE == 0,
		"Each thread of a merge holds as many entries."
	);

	using entry_type = top_selection_entry<T>;
	using sort_type =
		cub::BlockMergeSort<entry_type, REXLIB_CUDA_BLOCK_SIZE, items>;

	/// The candidates each thread reads of a tile before it takes them.
	static constexpr unsigned tile_items = 4;

	/// The elements kept at most: a whole tile fits after them, so that a
	/// tile needs at most one merge.
	static constexpr unsigned max_kept =
		capacity - tile_items * REXLIB_CUDA_BLOCK_SIZE;
	static_assert(
		capacity > tile_items * REXLIB_CUDA_BLOCK_SIZE,
		"A whole tile must fit after the elements kept."
	);

	/**
	 * @brief The place in its array of the element of a slot, of a given
	 * size.
	 *
	 * A merge reads and writes the slots of each thread together, `items`
	 * apart, which would fall in few banks of shared memory; one element, or
	 * one word for narrower ones, is skipped every 128 bytes of that stride,
	 * so that the threads of a warp reach distinct banks, while consecutive
	 * slots stay consecutive.
	 */
	template <std::size_t Size>
	static constexpr __host__ __device__ unsigned pad(unsigned slot) noexcept
	{
		constexpr unsigned period = 128U / Size;
		constexpr unsigned skip = Size < 4 ? 4U / Size : 1U;
		return slot + slot / period * skip;
	}

	struct entries_type
	{
		T values[pad<sizeof(T)>(capacity)];
		std::int64_t positions[pad<sizeof(std::int64_t)>(capacity)];
	};

	static __device__ T& value(entries_type &entries, unsigned slot) noexcept
	{
		return entries.values[pad<sizeof(T)>(slot)];
	}

	static __device__ std::int64_t& position(
		entries_type &entries,
		unsigned slot
	) noexcept
	{
		return entries.positions[pad<sizeof(std::int64_t)>(slot)];
	}

	union
	{
		entries_type entries;
		typename sort_type::TempStorage sort;
	};

	/// The count of entries held, which the warps of a block raise as they
	/// append candidates.
	unsigned count;
};

/**
 * @brief The elements a block keeps of a partition while it reads it.
 *
 * The elements kept are a run, sorted, at the start of the entries, and the
 * candidates that rank before the worst of them wait after it. When no
 * more fit, the run and the waiting candidates are sorted together, and the
 * first k are the new run. Every thread of the block calls each member, and
 * each holds the same counts.
 *
 * @tparam Order The order of the selection.
 * @tparam T The storage type of the values.
 * @tparam Capacity The entries the block holds.
 */
template <typename Order, typename T, unsigned Capacity>
class top_selection_block_run
{
public:
	using storage_type = top_selection_block_storage<T, Capacity>;
	using entry_type = top_selection_entry<T>;

	__device__ top_selection_block_run(
		const Order &order,
		storage_type &storage,
		std::uint64_t kept
	) noexcept
		: m_order(order)
		, m_storage(storage)
		, m_kept(kept)
		, m_count(0)
		, m_is_full(false)
		, m_worst()
	{
		if (threadIdx.x == 0)
		{
			m_storage.count = 0;
		}
		__syncthreads();
	}

	/// Take in the candidates of each thread, of a tile, that are to be
	/// kept.
	///
	/// Each warp appends its candidates where a count shared by the block
	/// tells, so the order of the entries waiting depends on the timing of
	/// the warps; the merge sorts them by a total order, so the run does
	/// not. A candidate that finds no room waits for the merge the block
	/// then makes, and is offered again; after a merge a whole tile fits.
	template <unsigned Items>
	__device__ void take(
		const bool (&is_valid)[Items],
		const entry_type (&candidates)[Items]
	) noexcept
	{
		bool is_pending[Items];
		for (unsigned item = 0; item < Items; ++item)
		{
			is_pending[item] = is_valid[item] && admits(candidates[item]);
		}

		for (;;)
		{
			append(is_pending, candidates);
			__syncthreads();
			m_count = m_storage.count;
			__syncthreads();
			if (m_count <= storage_type::capacity)
			{
				return;
			}

			m_count = storage_type::capacity;
			merge();
			for (unsigned item = 0; item < Items; ++item)
			{
				is_pending[item] = is_pending[item] && admits(candidates[item]);
			}
		}
	}

	/// Merge the candidates waiting into the run, which then holds the
	/// elements kept, each before the next.
	__device__ void finish() noexcept
	{
		merge();
	}

	/// The value of an element of the run.
	__device__ const T& get_value(std::uint64_t slot) const noexcept
	{
		return storage_type::value(
			m_storage.entries,
			static_cast<unsigned>(slot)
		);
	}

	/// The position of an element of the run.
	__device__ std::int64_t get_position(std::uint64_t slot) const noexcept
	{
		return storage_type::position(
			m_storage.entries,
			static_cast<unsigned>(slot)
		);
	}

private:
	const Order &m_order;
	storage_type &m_storage;
	std::uint64_t m_kept;
	unsigned m_count;
	bool m_is_full;
	entry_type m_worst;

	__device__ bool admits(const entry_type &candidate) const noexcept
	{
		return !m_is_full ||
			top_selection_entry_ranks_before<Order>{ m_order }(
				candidate,
				m_worst
			);
	}

	/// Append the pending candidates of each warp where there is room,
	/// leaving pending those past the end of the entries.
	template <unsigned Items>
	__device__ void append(
		bool (&is_pending)[Items],
		const entry_type (&candidates)[Items]
	) noexcept
	{
		constexpr unsigned all_lanes = 0xffffffffU;
		const unsigned lane = threadIdx.x % 32U;
		for (unsigned item = 0; item < Items; ++item)
		{
			const unsigned taken = __ballot_sync(all_lanes, is_pending[item]);
			if (taken == 0)
			{
				continue;
			}

			unsigned first = 0;
			if (lane == 0)
			{
				first = atomicAdd(
					&m_storage.count,
					static_cast<unsigned>(__popc(taken))
				);
			}
			first = __shfl_sync(all_lanes, first, 0);
			if (is_pending[item])
			{
				const auto slot = first + static_cast<unsigned>(
					__popc(taken & ((1U << lane) - 1U))
				);
				if (slot < storage_type::capacity)
				{
					storage_type::value(m_storage.entries, slot) =
						candidates[item].value;
					storage_type::position(m_storage.entries, slot) =
						candidates[item].position;
					is_pending[item] = false;
				}
			}
		}
	}

	__device__ void merge() noexcept
	{
		entry_type keys[storage_type::items];
		for (unsigned item = 0; item < storage_type::items; ++item)
		{
			const auto slot = threadIdx.x * storage_type::items + item;
			if (slot < m_count)
			{
				keys[item].value = storage_type::value(m_storage.entries, slot);
				keys[item].position =
					storage_type::position(m_storage.entries, slot);
			}
			else
			{
				keys[item].value = T();
				keys[item].position = -1;
			}
		}
		__syncthreads();

		typename storage_type::sort_type(m_storage.sort).Sort(
			keys,
			top_selection_entry_ranks_before<Order>{ m_order }
		);
		__syncthreads();

		for (unsigned item = 0; item < storage_type::items; ++item)
		{
			const auto slot = threadIdx.x * storage_type::items + item;
			storage_type::value(m_storage.entries, slot) = keys[item].value;
			storage_type::position(m_storage.entries, slot) =
				keys[item].position;
		}
		__syncthreads();

		if (m_count >= m_kept)
		{
			m_count = static_cast<unsigned>(m_kept);
			m_is_full = true;
			const auto worst = static_cast<unsigned>(m_kept - 1);
			m_worst.value = storage_type::value(m_storage.entries, worst);
			m_worst.position = storage_type::position(m_storage.entries, worst);
		}
		if (threadIdx.x == 0)
		{
			m_storage.count = m_count;
		}
		__syncthreads();
	}
};

/**
 * @brief Select the partitions of the lines of a pass, a block a partition.
 *
 * Each block takes whole work items, a grid-stride loop over them: one
 * partition of one line. It reads the candidates of the partition a tile
 * of one per thread at a time into its run, and then writes the elements
 * kept to the runs of the sink in scratch, or to the outputs.
 *
 * @tparam Order The order of the selection.
 * @tparam T The storage type of the source and of the values.
 * @tparam Candidates The candidates of a line:
 * @ref top_selection_source_candidates or
 * @ref top_selection_run_candidates.
 * @tparam Capacity The entries the block holds, of which at most
 * `top_selection_block_storage<T, Capacity>::max_kept` are kept.
 */
template <typename Order, typename T, typename Candidates, unsigned Capacity>
__global__ void __launch_bounds__(
	REXLIB_CUDA_BLOCK_SIZE,
	REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR
)
top_selection_block_kernel(
	Order order,
	top_selection_pass pass,
	flat_layout<3> lines,
	std::array<std::int64_t, 3> axis_strides,
	top_selection_memory memory
)
{
	using run_type = top_selection_block_run<Order, T, Capacity>;
	__shared__ typename run_type::storage_type storage;

	const auto item_count = pass.line_count * pass.partition_count;
	const auto quotient = pass.length / pass.partition_count;
	const auto remainder = pass.length % pass.partition_count;
	for (auto item = std::uint64_t(blockIdx.x); item < item_count;
		item += gridDim.x)
	{
		const auto line = item / pass.partition_count;
		const auto partition = item % pass.partition_count;
		const auto begin = partition * quotient +
			(partition < remainder ? partition : remainder);
		const auto end = begin + quotient + (partition < remainder ? 1 : 0);
		const auto offsets = locate(lines, line);
		const Candidates candidates(memory, offsets, axis_strides, pass, line);

		run_type run(order, storage, pass.kept);
		// Each thread reads its candidates of a tile, a block apart so that
		// the block's reads are coalesced, before it takes any.
		constexpr unsigned items = run_type::storage_type::tile_items;
		constexpr std::uint64_t tile_size =
			std::uint64_t(REXLIB_CUDA_BLOCK_SIZE) * items;
		for (auto first = begin; first < end; first += tile_size)
		{
			bool is_valid[items];
			typename run_type::entry_type tile[items];
			for (unsigned item = 0; item < items; ++item)
			{
				const auto index = first + item * REXLIB_CUDA_BLOCK_SIZE +
					threadIdx.x;
				is_valid[item] = index < end;
				tile[item] = candidates.get(is_valid[item] ? index : first);
			}
			run.take(is_valid, tile);
		}
		run.finish();

		if (pass.sink == reduction_sink::outputs)
		{
			auto *const values = static_cast<char*>(memory.values) + offsets[0];
			auto *const indices =
				static_cast<char*>(memory.indices) + offsets[1];
			for (auto slot = std::uint64_t(threadIdx.x); slot < pass.kept;
				slot += REXLIB_CUDA_BLOCK_SIZE)
			{
				const auto step = static_cast<std::int64_t>(slot);
				*reinterpret_cast<T*>(values + step * axis_strides[0]) =
					run.get_value(slot);
				*reinterpret_cast<std::int64_t*>(
					indices + step * axis_strides[1]
				) = run.get_position(slot);
			}
		}
		else
		{
			const auto base = item * pass.kept;
			auto *const values =
				static_cast<T*>(memory.run_values[pass.write_buffer]) + base;
			auto *const positions =
				memory.run_positions[pass.write_buffer] + base;
			for (auto slot = std::uint64_t(threadIdx.x); slot < pass.kept;
				slot += REXLIB_CUDA_BLOCK_SIZE)
			{
				values[slot] = run.get_value(slot);
				positions[slot] = run.get_position(slot);
			}
		}
		__syncthreads();
	}
}

/**
 * @brief Launch a pass of the block regime with the fewest entries a block
 * holds that its elements kept allow: a merge costs what it holds.
 */
template <typename Order, typename T, typename Candidates>
void launch_top_selection_block(
	cudaStream_t stream,
	unsigned grid_size,
	const Order &order,
	const top_selection_pass &pass,
	const flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const top_selection_memory &memory
)
{
	constexpr unsigned small = REXLIB_CUDA_TOP_SELECTION_SMALL_RUN_CAPACITY;
	constexpr unsigned large = REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY;
	static_assert(
		top_selection_block_storage<T, large>::max_kept >=
			REXLIB_CUDA_TOP_SELECTION_MAX_KEPT,
		"A block must hold the elements it keeps and a whole tile."
	);
	static_assert(small < large, "The small run must be the smaller.");

	if (pass.kept <= top_selection_block_storage<T, small>::max_kept)
	{
		top_selection_block_kernel<Order, T, Candidates, small>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				order, pass, lines, axis_strides, memory
			);
	}
	else
	{
		top_selection_block_kernel<Order, T, Candidates, large>
			<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
				order, pass, lines, axis_strides, memory
			);
	}
}

/**
 * @brief Stage every element of a group of lines as an entry of a
 * selection by sorting, line after line.
 *
 * @tparam T The storage type of the source.
 */
template <typename T>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
top_selection_stage_kernel(
	top_selection_sort_pass pass,
	flat_layout<3> lines,
	std::array<std::int64_t, 3> axis_strides,
	top_selection_memory memory
)
{
	auto *const entries =
		static_cast<top_selection_sort_entry<T>*>(memory.sort_entries);
	const auto count = pass.line_count * pass.length;
	const std::uint64_t step = std::uint64_t(gridDim.x) * blockDim.x;
	for (auto index = std::uint64_t(blockIdx.x) * blockDim.x + threadIdx.x;
		index < count; index += step)
	{
		const auto line = pass.first_line + index / pass.length;
		const auto position = index % pass.length;
		const auto offsets = locate(lines, line);
		const top_selection_source_candidates<T> candidates(
			memory,
			offsets,
			axis_strides,
			top_selection_pass{},
			line
		);
		const auto candidate = candidates.get(position);

		top_selection_sort_entry<T> entry;
		entry.line = line;
		entry.position = candidate.position;
		entry.slot = 0;
		entry.value = candidate.value;
		entries[index] = entry;
	}
}

/**
 * @brief Write the first entries of each line of a sorted group to the
 * outputs.
 *
 * @tparam T The storage type of the values.
 */
template <typename T>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE)
top_selection_gather_kernel(
	top_selection_sort_pass pass,
	flat_layout<3> lines,
	std::array<std::int64_t, 3> axis_strides,
	top_selection_memory memory
)
{
	const auto *const entries =
		static_cast<const top_selection_sort_entry<T>*>(memory.sort_entries);
	const auto count = pass.line_count * pass.kept;
	const std::uint64_t step = std::uint64_t(gridDim.x) * blockDim.x;
	for (auto index = std::uint64_t(blockIdx.x) * blockDim.x + threadIdx.x;
		index < count; index += step)
	{
		const auto line = index / pass.kept;
		const auto slot = static_cast<std::int64_t>(index % pass.kept);
		const auto &entry = entries[line * pass.length + slot];
		const auto offsets = locate(lines, entry.line);
		*reinterpret_cast<T*>(
			static_cast<char*>(memory.values) + offsets[0] +
				slot * axis_strides[0]
		) = entry.value;
		*reinterpret_cast<std::int64_t*>(
			static_cast<char*>(memory.indices) + offsets[1] +
				slot * axis_strides[1]
		) = entry.position;
	}
}

/**
 * @brief Launch a pass of a selection by warps or by blocks over a source
 * of given storage type.
 *
 * A @ref top_selection_launch_signature.
 *
 * @tparam Order The order of the selection, default constructible.
 * @tparam T The storage type of the source and of the values.
 */
template <typename Order, typename T>
void launch_top_selection(
	cudaStream_t stream,
	unsigned grid_size,
	const top_selection_pass &pass,
	const flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const top_selection_memory &memory
)
{
	static_assert(
		sizeof(Order) + sizeof(top_selection_pass) + sizeof(lines) +
			sizeof(axis_strides) + sizeof(top_selection_memory) <=
			max_kernel_parameter_size,
		"The parameters of the kernel are larger than a kernel can take."
	);

	if (grid_size == 0)
	{
		return;
	}

	const Order order = Order();
	if (pass.regime == top_selection_regime::warp)
	{
		static_assert(
			REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH <= 8 * 32,
			"A warp sorts at most 8 slots a lane."
		);
		// The fewest slots that hold a line: a sort costs what it holds.
		if (pass.length <= 32)
		{
			top_selection_warp_kernel<Order, T, 1>
				<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
					order, pass, lines, axis_strides, memory
				);
		}
		else if (pass.length <= 64)
		{
			top_selection_warp_kernel<Order, T, 2>
				<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
					order, pass, lines, axis_strides, memory
				);
		}
		else if (pass.length <= 128)
		{
			top_selection_warp_kernel<Order, T, 4>
				<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
					order, pass, lines, axis_strides, memory
				);
		}
		else
		{
			top_selection_warp_kernel<Order, T, 8>
				<<<grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
					order, pass, lines, axis_strides, memory
				);
		}
	}
	else if (pass.source == reduction_source::scratch)
	{
		launch_top_selection_block<Order, T, top_selection_run_candidates<T>>(
			stream, grid_size, order, pass, lines, axis_strides, memory
		);
	}
	else
	{
		launch_top_selection_block<
			Order,
			T,
			top_selection_source_candidates<T>
		>(stream, grid_size, order, pass, lines, axis_strides, memory);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/**
 * @brief Launch the selection by sorting of a group of lines over a source
 * of given storage type.
 *
 * A @ref top_selection_sort_signature.
 *
 * @tparam Order The order of the selection, default constructible.
 * @tparam T The storage type of the source and of the values.
 */
template <typename Order, typename T>
void launch_top_selection_sort(
	cudaStream_t stream,
	const top_selection_sort_pass &pass,
	const flat_layout<3> &lines,
	const std::array<std::int64_t, 3> &axis_strides,
	const top_selection_memory &memory
)
{
	static_assert(
		sizeof(T) <= sizeof(std::uint64_t) &&
			sizeof(top_selection_sort_entry<T>) ==
			make_top_selection_sort_entry_size(sizeof(T)),
		"An entry must have the size its plan sizes the scratch with."
	);

	const auto count = pass.line_count * pass.length;
	if (count == 0 || pass.kept == 0)
	{
		return;
	}

	top_selection_stage_kernel<T>
		<<<pass.stage_grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
			pass, lines, axis_strides, memory
		);
	REXLIB_CUDA_CHECK( cudaGetLastError() );

	auto storage_bytes = static_cast<std::size_t>(pass.sort_storage_bytes);
	REXLIB_CUDA_CHECK(
		cub::DeviceMergeSort::SortKeys(
			memory.sort_storage,
			storage_bytes,
			static_cast<top_selection_sort_entry<T>*>(memory.sort_entries),
			static_cast<std::int64_t>(count),
			top_selection_sort_entry_ranks_before<Order>{ Order() },
			stream
		)
	);

	top_selection_gather_kernel<T>
		<<<pass.gather_grid_size, REXLIB_CUDA_BLOCK_SIZE, 0, stream>>>(
			pass, lines, axis_strides, memory
		);
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

/**
 * @brief Size the temporary storage of the sort of a selection by sorting
 * over a source of given storage type.
 *
 * A @ref top_selection_sort_storage_signature.
 *
 * @tparam Order The order of the selection, default constructible.
 * @tparam T The storage type of the source.
 */
template <typename Order, typename T>
std::size_t size_top_selection_sort_storage(std::uint64_t entry_count)
{
	std::size_t result = 0;
	REXLIB_CUDA_CHECK(
		cub::DeviceMergeSort::SortKeys(
			nullptr,
			result,
			static_cast<top_selection_sort_entry<T>*>(nullptr),
			static_cast<std::int64_t>(entry_count),
			top_selection_sort_entry_ranks_before<Order>{ Order() },
			cudaStream_t()
		)
	);
	return result;
}

} // namespace cuda
} // namespace rexlib
