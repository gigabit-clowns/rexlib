// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Find how many of the first entries of a merge come from its first
 * range.
 *
 * It is what @ref merge_sorted takes from the first range by the time it
 * has written a number of entries, so the merge can be cut there: the
 * merges of the parts before and after the cut give, one after the other,
 * what the whole merge gives.
 *
 * @tparam Entry The type of the entries.
 * @tparam Before The order of the entries, as merge_sorted takes it.
 * @param first The start of the first range.
 * @param first_count The number of entries of the first range.
 * @param second The start of the second range.
 * @param second_count The number of entries of the second range.
 * @param merged_count The number of entries merged, at most those of both
 * ranges.
 * @param before The order. Both ranges are sorted by it.
 * @return std::size_t The number of entries of the first range among them.
 * The others are of the second range.
 */
template <typename Entry, typename Before>
std::size_t find_merge_split(
	const Entry *first,
	std::size_t first_count,
	const Entry *second,
	std::size_t second_count,
	std::size_t merged_count,
	const Before &before
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "find_merge_split.inl"
