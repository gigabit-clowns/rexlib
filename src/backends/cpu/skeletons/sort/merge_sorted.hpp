// SPDX-License-Identifier: GPL-3.0-only

#pragma once

namespace rexlib
{
namespace cpu
{

/**
 * @brief Merge two sorted ranges into one.
 *
 * The merge is stable: of two entries that tie, the one of the first range
 * goes first, and those of one range keep their order.
 *
 * No branch depends on how two entries compare, but for one that finds the
 * ranges already in order.
 *
 * @tparam Entry The type of the entries, trivially copyable.
 * @tparam Before The order of the entries, invoked as before(x, y). It
 * tells whether x goes before y, and it does not for two that tie.
 * @param first The start of the first range.
 * @param first_end The end of the first range.
 * @param second The start of the second range.
 * @param second_end The end of the second range.
 * @param output Where the merged range starts. It overlaps neither range.
 * @param before The order. Both ranges are sorted by it.
 */
template <typename Entry, typename Before>
void merge_sorted(
	const Entry *first,
	const Entry *first_end,
	const Entry *second,
	const Entry *second_end,
	Entry *output,
	const Before &before
) noexcept;

} // namespace cpu
} // namespace rexlib

#include "merge_sorted.inl"
