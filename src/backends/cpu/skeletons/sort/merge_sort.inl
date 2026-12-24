// SPDX-License-Identifier: GPL-3.0-only

#include "merge_sort.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/skeletons/sort/merge_sorted.hpp>

namespace rexlib
{
namespace cpu
{
namespace detail
{

/**
 * @brief Insert entries one by one into a sorted range, which may be the
 * range they are in.
 */
template <typename Entry, typename Before>
inline
void insertion_sort_into(
	const Entry *entries,
	Entry *sorted,
	std::size_t count,
	const Before &before
) noexcept
{
	for (std::size_t i = 0; i < count; ++i)
	{
		const Entry inserted = entries[i];
		auto hole = i;
		while (hole > 0 && before(inserted, sorted[hole - 1]))
		{
			sorted[hole] = sorted[hole - 1];
			--hole;
		}
		sorted[hole] = inserted;
	}
}

} // namespace detail

template <typename Entry, typename Before>
inline
void merge_sort(
	Entry *entries,
	Entry *spare,
	std::size_t count,
	const Before &before
) noexcept
{
	if (count <= REXLIB_MERGE_SORT_RUN_SIZE)
	{
		detail::insertion_sort_into(entries, entries, count, before);
		return;
	}

	const auto half = count / 2;
	merge_sort_into(entries, spare, half, before);
	merge_sort_into(entries + half, spare + half, count - half, before);
	merge_sorted(
		spare,
		spare + half,
		spare + half,
		spare + count,
		entries,
		before
	);
}

template <typename Entry, typename Before>
inline
void merge_sort_into(
	Entry *entries,
	Entry *sorted,
	std::size_t count,
	const Before &before
) noexcept
{
	if (count <= REXLIB_MERGE_SORT_RUN_SIZE)
	{
		detail::insertion_sort_into(entries, sorted, count, before);
		return;
	}

	const auto half = count / 2;
	merge_sort(entries, sorted, half, before);
	merge_sort(entries + half, sorted + half, count - half, before);
	merge_sorted(
		entries,
		entries + half,
		entries + half,
		entries + count,
		sorted,
		before
	);
}

} // namespace cpu
} // namespace rexlib
