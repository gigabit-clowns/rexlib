// SPDX-License-Identifier: GPL-3.0-only

#include "slice_shell_statistic.hpp"

#include <algorithm>

namespace rexlib
{
namespace cuda
{

void measure_shell_scratch(
	const slice_matching_layout &layout,
	const slice_matching_run_extents &extents,
	slice_matching_scratch_sizes &sizes
) noexcept
{
	const auto column_total = layout.get_count(slice_matching_group::columns);
	const auto reduced_columns =
		layout.get_reduced_count(slice_matching_group::columns);
	const auto reduced_shifts =
		layout.get_reduced_count(slice_matching_group::shifts);
	const auto kept_shifts =
		layout.get_count(slice_matching_group::shifts) / reduced_shifts;
	const auto images = layout.get_first_image(extents.row_group_count);
	const auto shells = layout.get_slice_extent() / 2 + 1;

	// A run holds whole kept columns, but for one cut at each of its ends.
	const auto kept_columns = std::min(
		column_total / reduced_columns,
		extents.column_count / reduced_columns +
			(reduced_columns > 1 ? 2 : 0)
	);
	const auto units =
		extents.pairing_count * images * kept_columns * kept_shifts;
	const auto folds = folds_shell_units(
		layout.get_reduced_count(slice_matching_group::pairing),
		layout.get_reduced_count(slice_matching_group::images)
	);

	// The columns of a unit: those of its kept column in the run.
	const auto unit_columns = std::min(reduced_columns, extents.column_count);
	const auto to_size = [] (std::int64_t bytes)
	{
		return static_cast<std::size_t>(bytes);
	};

	sizes.lists = to_size(units * unit_columns * 4);
	sizes.counts = to_size(units * 4);
	sizes.marks = to_size(
		units * unit_columns * reduced_shifts * layout.get_real_size()
	);
	sizes.mark_sums = to_size(units * unit_columns * 8);
	sizes.terms = static_cast<std::size_t>(
		units * layout.get_padded_sample_count() * 2 * 8
	);
	sizes.unit_shells = folds
		? static_cast<std::size_t>(units * 2 * shells * 8)
		: 0;
}

} // namespace cuda
} // namespace rexlib
