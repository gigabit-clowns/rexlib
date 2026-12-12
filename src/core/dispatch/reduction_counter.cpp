// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/reduction_counter.hpp>

#include <algorithm>

namespace rexlib
{

std::vector<std::size_t> make_reduction_counter(span<const std::size_t> axes)
{
	std::vector<std::size_t> sorted(axes.begin(), axes.end());
	std::sort(sorted.begin(), sorted.end());
	sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
	return sorted;
}

} // namespace rexlib
