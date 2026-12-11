// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/reduction/reduction_counters.hpp>

#include <rexlib/core/dispatch/reduction_counter.hpp>

namespace rexlib
{
namespace cpu
{

std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> /*axes*/,
	no_index_tag
)
{
	return {};
}

std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	linear_index_tag
)
{
	return { make_reduction_counter(axes) };
}

std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	multidimensional_index_tag
)
{
	std::vector<std::vector<std::size_t>> counters;
	for (const auto axis : make_reduction_counter(axes))
	{
		counters.push_back({ axis });
	}
	return counters;
}

} // namespace cpu
} // namespace rexlib
