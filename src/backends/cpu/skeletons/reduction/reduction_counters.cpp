// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/reduction/reduction_counters.hpp>

#include <algorithm>

namespace rexlib
{
namespace cpu
{

namespace
{

/// The reduced axes, ascending and each once.
std::vector<std::size_t> sort_axes(span<const std::size_t> axes)
{
	std::vector<std::size_t> sorted(axes.begin(), axes.end());
	std::sort(sorted.begin(), sorted.end());
	sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
	return sorted;
}

} // anonymous namespace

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
	return { sort_axes(axes) };
}

std::vector<std::vector<std::size_t>> make_reduction_counters(
	span<const std::size_t> axes,
	multidimensional_index_tag
)
{
	std::vector<std::vector<std::size_t>> counters;
	for (const auto axis : sort_axes(axes))
	{
		counters.push_back({ axis });
	}
	return counters;
}

} // namespace cpu
} // namespace rexlib
