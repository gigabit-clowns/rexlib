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
	const auto kept_shifts =
		layout.get_count(slice_matching_group::shifts) /
		layout.get_reduced_count(slice_matching_group::shifts);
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

	sizes.terms = static_cast<std::size_t>(
		units * layout.get_padded_sample_count() * 2 * 8
	);
	sizes.unit_shells = folds
		? static_cast<std::size_t>(units * 2 * shells * 8)
		: 0;
}

} // namespace cuda
} // namespace rexlib
