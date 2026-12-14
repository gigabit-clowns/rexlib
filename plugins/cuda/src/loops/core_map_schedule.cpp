// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_schedule.hpp"

#include "../config.hpp"
#include "../hardware/device_profile.hpp"

#include <algorithm>

namespace rexlib
{
namespace cuda
{

core_map_schedule make_core_map_schedule(
	const core_walk &walk,
	std::int64_t core_stride,
	std::int64_t batch_stride
) noexcept
{
	const auto core_count = walk.get_count();
	if (walk.get_rank() != 0 && batch_stride != 0 &&
		batch_stride < core_stride)
	{
		return core_map_schedule{
			core_map_regime::batch_inner,
			1,
			fast_divisor(
				std::max<std::uint32_t>(
					1,
					std::min<std::uint32_t>(
						core_count,
						REXLIB_CUDA_CORE_MAP_CHUNK
					)
				)
			)
		};
	}
	const std::uint32_t item_size = REXLIB_CUDA_CORE_MAP_ITEM_SIZE;
	if (core_count >= item_size)
	{
		return core_map_schedule{
			core_map_regime::tiles,
			1,
			fast_divisor(item_size)
		};
	}
	const auto span = std::max<std::uint32_t>(core_count, 1);
	const auto rows = std::min<std::uint32_t>(
		(item_size + span - 1) / span,
		REXLIB_CUDA_BLOCK_SIZE
	);
	return core_map_schedule{core_map_regime::tiles, rows, fast_divisor(span)};
}

launch_geometry make_core_map_geometry(
	const core_map_schedule &schedule,
	std::uint64_t batch_count,
	std::uint32_t core_count,
	const device_profile &profile
) noexcept
{
	if (schedule.regime == core_map_regime::batch_inner)
	{
		return make_launch_geometry(
			schedule.get_item_count(batch_count, core_count),
			profile
		);
	}
	const auto items = schedule.get_item_count(batch_count, core_count);
	const std::uint64_t filled =
		std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;
	const auto limit =
		std::min<std::uint64_t>(filled, profile.get_max_grid_size());
	return launch_geometry{
		static_cast<unsigned>(std::min(items, limit)),
		REXLIB_CUDA_BLOCK_SIZE
	};
}

} // namespace cuda
} // namespace rexlib
