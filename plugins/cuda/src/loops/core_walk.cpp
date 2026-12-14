// SPDX-License-Identifier: GPL-3.0-only

#include "core_walk.hpp"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cuda
{

core_walk make_core_walk(const device_core &core)
{
	std::vector<std::size_t> axes;
	std::uint64_t count = 1;
	for (std::size_t axis = 0; axis < core.get_rank(); ++axis)
	{
		const auto extent = static_cast<std::uint64_t>(core.get_extent(axis));
		count *= extent;
		if (extent != 1)
		{
			axes.push_back(axis);
		}
	}
	if (count > std::numeric_limits<std::uint32_t>::max())
	{
		throw std::invalid_argument(
			"make_core_walk: The core has 2^32 positions or more."
		);
	}
	std::sort(
		axes.begin(),
		axes.end(),
		[&core] (std::size_t left, std::size_t right)
		{
			const auto left_stride = std::llabs(core.get_stride(left));
			const auto right_stride = std::llabs(core.get_stride(right));
			return left_stride < right_stride ||
				(left_stride == right_stride && left > right);
		}
	);

	core_walk walk;
	for (const auto axis : axes)
	{
		walk.add_step(
			axis,
			static_cast<std::uint32_t>(core.get_extent(axis))
		);
	}
	return walk;
}

} // namespace cuda
} // namespace rexlib
