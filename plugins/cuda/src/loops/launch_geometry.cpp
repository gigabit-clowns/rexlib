// SPDX-License-Identifier: GPL-3.0-only

#include "launch_geometry.hpp"

#include "../config.hpp"
#include "../hardware/device_profile.hpp"

#include <algorithm>

namespace rexlib
{
namespace cuda
{

launch_geometry make_launch_geometry(
	std::uint64_t count,
	const device_profile &profile
) noexcept
{
	const std::uint64_t block_size = REXLIB_CUDA_BLOCK_SIZE;
	const std::uint64_t needed = (count + block_size - 1) / block_size;
	const std::uint64_t filled =
		std::uint64_t(profile.get_multiprocessor_count()) *
		REXLIB_CUDA_BLOCKS_PER_MULTIPROCESSOR;
	const std::uint64_t limit =
		std::min<std::uint64_t>(filled, profile.get_max_grid_size());

	return launch_geometry{
		static_cast<unsigned>(std::min(needed, limit)),
		static_cast<unsigned>(block_size)
	};
}

} // namespace cuda
} // namespace rexlib
