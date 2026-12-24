// SPDX-License-Identifier: GPL-3.0-only

#include "find_merge_split.hpp"

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename Entry, typename Before>
inline
std::size_t find_merge_split(
	const Entry *first,
	std::size_t first_count,
	const Entry *second,
	std::size_t second_count,
	std::size_t merged_count,
	const Before &before
) noexcept
{
	auto low = merged_count - std::min(merged_count, second_count);
	auto high = std::min(merged_count, first_count);
	while (low < high)
	{
		// The entry of the first range at the middle is among those merged
		// unless the last of the second range beside it goes before it.
		const auto middle = low + (high - low) / 2;
		if (before(second[merged_count - middle - 1], first[middle]))
		{
			high = middle;
		}
		else
		{
			low = middle + 1;
		}
	}
	return low;
}

} // namespace cpu
} // namespace rexlib
