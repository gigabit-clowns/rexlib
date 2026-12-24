// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Sort entries in place.
 *
 * The sort is stable: entries that tie keep their order. It allocates
 * nothing.
 *
 * @tparam Entry The type of the entries, trivially copyable.
 * @tparam Before The order of the entries, as merge_sorted takes it.
 * @param entries The entries.
 * @param spare Space for as many entries, whose contents are lost. It does
 * not overlap them.
 * @param count The number of entries.
 * @param before The order.
 */
template <typename Entry, typename Before>
void merge_sort(
	Entry *entries,
	Entry *spare,
	std::size_t count,
	const Before &before
) noexcept;

/**
 * @brief Sort entries into another range.
 *
 * As @ref merge_sort, but the sorted entries are written into the other
 * range, and the contents of theirs are lost.
 *
 * @tparam Entry The type of the entries, trivially copyable.
 * @tparam Before The order of the entries, as merge_sorted takes it.
 * @param entries The entries.
 * @param sorted Where the sorted entries start. It does not overlap them.
 * @param count The number of entries.
 * @param before The order.
 */
template <typename Entry, typename Before>
void merge_sort_into(
	Entry *entries,
	Entry *sorted,
	std::size_t count,
	const Before &before
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "merge_sort.inl"
