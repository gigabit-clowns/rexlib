// SPDX-License-Identifier: GPL-3.0-only

#include "slice_likelihood_statistic.hpp"

#include <algorithm>

namespace rexlib
{
namespace cuda
{

void measure_likelihood_scratch(
	const slice_matching_layout &layout,
	const slice_matching_run_extents &extents,
	slice_matching_scratch_sizes &sizes
) noexcept
{
	const auto pairing_count = extents.pairing_count;
	const auto column_count = extents.column_count;
	const auto row_group_count = extents.row_group_count;
	const auto image_count = layout.get_count(slice_matching_group::images);
	const auto shift_count = layout.get_count(slice_matching_group::shifts);
	const auto reduced_images =
		layout.get_reduced_count(slice_matching_group::images);
	const auto kept_shifts =
		shift_count / layout.get_reduced_count(slice_matching_group::shifts);
	const auto images = layout.get_first_image(row_group_count);
	const auto rows = images * shift_count;
	const auto slices = pairing_count * column_count;
	const auto parts = layout.get_part_count();
	const auto real_size = layout.get_real_size();
	constexpr auto list_chunk = slice_matching_layout::list_chunk;

	// A run holds whole kept images, but for one cut at each of its ends.
	const auto kept_images = std::min(
		image_count / reduced_images,
		images / reduced_images + (reduced_images > 1 ? 2 : 0)
	);
	const auto reduced_slices =
		layout.get_reduced_count(slice_matching_group::pairing) *
		layout.get_reduced_count(slice_matching_group::columns);
	const auto folds_twice = reduced_slices > 1;

	const auto to_size = [] (std::int64_t bytes)
	{
		return static_cast<std::size_t>(bytes);
	};
	sizes.live = to_size(pairing_count * images * column_count);
	sizes.flags = to_size(pairing_count * row_group_count * column_count);
	sizes.lists = to_size(pairing_count * row_group_count * column_count * 4);
	sizes.counts = to_size(
		pairing_count * row_group_count *
		((column_count + list_chunk - 1) / list_chunk + 1) * 4
	);
	sizes.power_parts =
		to_size(pairing_count * images * column_count * parts * real_size);
	sizes.cross_parts =
		to_size(pairing_count * rows * column_count * parts * real_size);
	sizes.column_sums = folds_twice
		? to_size(slices * kept_images * kept_shifts * 8)
		: 0;
}

} // namespace cuda
} // namespace rexlib
