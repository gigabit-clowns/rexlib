// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Device code: included by `.cu` files only.

#include "core_map_schedule.hpp"
#include "core_walk.hpp"
#include "elementwise_launch.hpp"
#include "flat_layout.hpp"
#include "launch_geometry.hpp"
#include "reduction_launch.hpp"

#include "../config.hpp"
#include "../hardware/error.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>

#include <cuda_runtime.h>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Run a core map by work items of some batch elements and a span of
 * their cores, as @ref core_map_regime::tiles describes.
 *
 * A block takes a contiguous range of items. When it reaches the batch
 * elements of a new item, its threads build their maps, one each, into
 * shared memory; then they compute the positions of the item, adjacent
 * threads taking adjacent positions of the walk. Every thread of the block
 * reaches every barrier.
 *
 * @tparam CoreMap The core map: its `map_type`, trivially copyable and
 * destructible, is made by `make_map` from the offsets of a batch element,
 * and `operator()` computes a position from the map and the position.
 * @tparam Operands Number of operands.
 * @param core_map The core map.
 * @param layout The layout of the batch elements.
 * @param walk The walk of the core.
 * @param schedule The schedule, of regime @ref core_map_regime::tiles.
 */
template <typename CoreMap, std::size_t Operands>
__global__ void __launch_bounds__(REXLIB_CUDA_BLOCK_SIZE) core_map_tiles_kernel(
	CoreMap core_map,
	flat_layout<Operands> layout,
	core_walk walk,
	core_map_schedule schedule
)
{
	using map_type = typename CoreMap::map_type;
	static_assert(
		std::is_trivially_copyable<map_type>::value &&
			std::is_trivially_destructible<map_type>::value,
		"The map of a core map must be trivially copyable and destructible."
	);
	static_assert(
		REXLIB_CUDA_BLOCK_SIZE * sizeof(map_type) <= 48 * 1024,
		"The maps of a block must fit in the shared memory of a block."
	);
	// Raw storage for the maps of a work item.
	__shared__ alignas(map_type)
		unsigned char storage[REXLIB_CUDA_BLOCK_SIZE * sizeof(map_type)];
	auto *const maps = reinterpret_cast<map_type*>(storage);

	const auto batch_count = layout.get_element_count();
	const auto core_count = walk.get_count();
	const auto rows = schedule.rows;
	const auto span = schedule.span.get_divisor();
	const auto spans = (std::uint64_t(core_count) + span - 1) / span;
	const auto items = schedule.get_item_count(batch_count, core_count);
	const auto per_block = (items + gridDim.x - 1) / gridDim.x;
	const auto begin = per_block * blockIdx.x;
	const auto end = begin + per_block < items ? begin + per_block : items;

	// The group of rows and the span of the item, stepped item by item.
	auto group = begin / spans;
	auto span_index = begin - group * spans;
	bool is_built = false;
	for (auto item = begin; item < end; ++item)
	{
		const auto first_row = group * rows;
		const auto rows_left = batch_count - first_row;
		const auto group_rows =
			rows_left < rows ? static_cast<std::uint32_t>(rows_left) : rows;
		if (!is_built)
		{
			__syncthreads();
			for (auto row = threadIdx.x; row < group_rows; row += blockDim.x)
			{
				new (&maps[row]) map_type(
					core_map.make_map(
						locate(layout, first_row + row)
					)
				);
			}
			__syncthreads();
			is_built = true;
		}

		const auto first = static_cast<std::uint32_t>(span_index) * span;
		const auto width = core_count - first < span
			? core_count - first
			: span;
		if (rows == 1)
		{
			const map_type map = maps[0];
			for (auto f = threadIdx.x; f < width; f += blockDim.x)
			{
				core_map(map, walk.get_position(first + f));
			}
		}
		else
		{
			// Several rows take whole cores: the width is the span.
			const auto count = group_rows * width;
			for (auto f = threadIdx.x; f < count; f += blockDim.x)
			{
				const auto row = schedule.span.divide(f);
				core_map(
					maps[row],
					walk.get_position(first + f - row * width)
				);
			}
		}

		if (++span_index == spans)
		{
			span_index = 0;
			++group;
			is_built = false;
		}
	}
}

/**
 * @brief Run a core map by chunks of the cores of each batch element, as
 * @ref core_map_regime::batch_inner describes.
 *
 * A thread takes a batch element and a chunk of its core, builds the map
 * and computes the positions of the chunk, adjacent threads taking adjacent
 * batch elements.
 *
 * @tparam CoreMap The core map, as @ref core_map_tiles_kernel takes it.
 * @tparam Operands Number of operands.
 * @param core_map The core map.
 * @param layout The layout of the batch elements.
 * @param walk The walk of the core.
 * @param schedule The schedule, of regime @ref core_map_regime::batch_inner.
 */
template <typename CoreMap, std::size_t Operands>
__global__ void core_map_batch_inner_kernel(
	CoreMap core_map,
	flat_layout<Operands> layout,
	core_walk walk,
	core_map_schedule schedule
)
{
	const auto batch_count = layout.get_element_count();
	const auto core_count = walk.get_count();
	const auto span = schedule.span.get_divisor();
	const auto items = schedule.get_item_count(batch_count, core_count);
	const auto stride = get_grid_stride();
	for (auto item = get_grid_stride_start(); item < items; item += stride)
	{
		const auto map = core_map.make_map(
			locate(layout, item % batch_count)
		);
		const auto first =
			static_cast<std::uint32_t>(item / batch_count) * span;
		const auto end = core_count - first < span
			? core_count
			: first + span;
		for (auto number = first; number < end; ++number)
		{
			core_map(map, walk.get_position(number));
		}
	}
}

/**
 * @brief Launch a core map over the batch elements of a layout.
 *
 * Launches nothing for an empty grid.
 *
 * @tparam CoreMap The core map, as @ref core_map_tiles_kernel takes it.
 * @tparam Operands Number of operands.
 * @param stream The stream the work is issued on.
 * @param geometry The geometry of the launch, from
 * @ref make_core_map_geometry.
 * @param layout The layout of the batch elements, each operand at the
 * first element of its core.
 * @param walk The walk of the core.
 * @param schedule The schedule.
 * @param core_map The core map.
 *
 * @throws error If the launch fails.
 */
template <typename CoreMap, std::size_t Operands>
void launch_core_map(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<Operands> &layout,
	const core_walk &walk,
	const core_map_schedule &schedule,
	const CoreMap &core_map
)
{
	static_assert(
		sizeof(CoreMap) + sizeof(flat_layout<Operands>) + sizeof(core_walk) +
			sizeof(core_map_schedule) <= max_kernel_parameter_size,
		"The parameters of the kernel are larger than a kernel can take."
	);
	if (geometry.grid_size == 0)
	{
		return;
	}
	if (schedule.regime == core_map_regime::tiles)
	{
		core_map_tiles_kernel<<<
			geometry.grid_size,
			geometry.block_size,
			0,
			stream
		>>>(core_map, layout, walk, schedule);
	}
	else
	{
		core_map_batch_inner_kernel<<<
			geometry.grid_size,
			geometry.block_size,
			0,
			stream
		>>>(core_map, layout, walk, schedule);
	}
	REXLIB_CUDA_CHECK( cudaGetLastError() );
}

} // namespace cuda
} // namespace rexlib
