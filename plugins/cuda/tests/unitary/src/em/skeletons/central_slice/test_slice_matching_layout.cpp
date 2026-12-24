// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/slice_likelihood_statistic.hpp>
#include <em/skeletons/central_slice/slice_matching_layout.hpp>
#include <em/skeletons/central_slice/slice_samples.hpp>
#include <em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cuda;

namespace
{

/// The batch extents of the inputs of a matching: scores, images, volumes,
/// transforms, shifts, CTF parameters and radial weights.
using batch_list = std::array<std::vector<std::size_t>, 7>;

constexpr std::size_t slice_extent = 8;
constexpr std::size_t no_limit = std::numeric_limits<std::size_t>::max();

const slice_matching_inputs inputs = {
	{{ 0, slice_matching_inputs::none }}, 0, 1, 2, 3, 4, 5, 6
};

const std::array<slice_matching_tile, 3> tiles = {{
	{ 8, 128 }, { 32, 128 }, { 128, 64 }
}};

const slice_matching_run_rules score_rules = {
	make_span(tiles), false, &measure_likelihood_scratch
};

operand_descriptor make_descriptor(
	std::vector<std::size_t> extents,
	const std::vector<std::size_t> &core
)
{
	extents.insert(extents.end(), core.begin(), core.end());
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

/**
 * @brief The plan of a matching of slices of 8 samples a side whose
 * operands are contiguous.
 */
slice_matching_layout_plan make_plan(
	const batch_list &batches,
	const operand_descriptor *prior = nullptr
)
{
	const std::array<std::vector<std::size_t>, 7> cores = {{
		{}, { 8, 5 }, { 8, 8, 8 }, { 3, 4 }, { 2 }, { 4 }, { 5 }
	}};
	std::vector<operand_descriptor> descriptors;
	for (std::size_t input = 0; input < batches.size(); ++input)
	{
		descriptors.push_back(make_descriptor(batches[input], cores[input]));
	}
	const std::array<operand_descriptor, 1> outputs = { descriptors[0] };
	if (prior != nullptr)
	{
		descriptors[0] = *prior;
	}

	const std::array<std::size_t, 7> ranks = {{ 0, 2, 3, 2, 1, 1, 1 }};
	const std::array<std::size_t, 2> shift_inputs = {{ 4, 0 }};
	return slice_matching_layout_plan(
		make_span(outputs),
		make_span(descriptors),
		make_span(ranks),
		1,
		2,
		3,
		make_span(shift_inputs)
	);
}

slice_matching_layout make_layout(
	const slice_matching_layout_plan &plan,
	std::size_t scratch_bytes = no_limit
)
{
	return slice_matching_layout(
		plan, inputs, 4, score_rules, 16, scratch_bytes
	);
}

/**
 * @brief The row of an element of a group, as a vector.
 */
std::vector<std::int64_t> get_row(
	const slice_matching_layout &layout,
	slice_matching_group group,
	std::int64_t element
)
{
	const auto values = layout.get_offsets();
	const auto width =
		static_cast<std::int64_t>(slice_matching_column_count);
	const auto *first =
		values.data() + layout.get_start(group) + element * width;
	return std::vector<std::int64_t>(first, first + width);
}

using row = std::vector<std::int64_t>;

/// What the runs of a layout were seen to do.
struct run_summary
{
	std::size_t count = 0;
	std::int64_t pairing_count = 0;
	std::int64_t column_count = 0;
	std::int64_t row_group_count = 0;
	/// Whether an element of the output has hypotheses in two runs.
	bool splits_element = false;
};

/**
 * @brief Check that the runs of a layout cover every hypothesis once, in
 * order, each range of slices extracted by its first run, and tell what
 * they do.
 */
run_summary check_runs(const slice_matching_layout &layout)
{
	const auto pairing_total = layout.get_count(slice_matching_group::pairing);
	const auto column_total = layout.get_count(slice_matching_group::columns);
	const auto row_group_total = layout.get_row_group_count();
	const auto runs = layout.get_runs();
	REQUIRE( !runs.empty() );

	run_summary summary;
	summary.count = runs.size();
	summary.pairing_count = runs[0].pairing_count;
	summary.column_count = runs[0].column_count;
	summary.row_group_count = runs[0].row_group_count;

	const auto reduced_pairing =
		layout.get_reduced_count(slice_matching_group::pairing);
	const auto reduced_columns =
		layout.get_reduced_count(slice_matching_group::columns);
	const auto reduced_images =
		layout.get_reduced_count(slice_matching_group::images);
	std::map<std::tuple<std::int64_t, std::int64_t, std::int64_t>, int> uses;

	std::int64_t pairing = 0;
	std::int64_t column = 0;
	std::int64_t row_group = 0;
	for (const auto &run : runs)
	{
		CHECK( run.first_pairing == pairing );
		CHECK( run.first_column == column );
		CHECK( run.first_row_group == row_group );
		CHECK( run.extracts == (row_group == 0) );
		CHECK( run.pairing_count >= 1 );
		CHECK( run.column_count >= 1 );
		CHECK( run.row_group_count >= 1 );
		CHECK( run.pairing_count <= summary.pairing_count );
		CHECK( run.column_count <= summary.column_count );
		CHECK( run.row_group_count <= summary.row_group_count );

		const auto first_image = layout.get_first_image(run.first_row_group);
		const auto last_image = layout.get_first_image(
			run.first_row_group + run.row_group_count
		) - 1;
		for (
			auto p = run.first_pairing / reduced_pairing;
			p <= (run.first_pairing + run.pairing_count - 1) / reduced_pairing;
			++p
		)
		{
			for (
				auto c = run.first_column / reduced_columns;
				c <= (run.first_column + run.column_count - 1) / reduced_columns;
				++c
			)
			{
				for (
					auto i = first_image / reduced_images;
					i <= last_image / reduced_images;
					++i
				)
				{
					++uses[std::make_tuple(p, c, i)];
				}
			}
		}

		row_group += run.row_group_count;
		if (row_group == row_group_total)
		{
			row_group = 0;
			column += run.column_count;
			if (column == column_total)
			{
				column = 0;
				pairing += run.pairing_count;
			}
		}
	}
	CHECK( pairing == pairing_total );
	CHECK( column == 0 );
	CHECK( row_group == 0 );

	summary.splits_element = std::any_of(
		uses.begin(),
		uses.end(),
		[] (const auto &use) { return use.second > 1; }
	);
	return summary;
}

/**
 * @brief Lay a matching out under each of a sweep of budgets, and check
 * what holds under all of them.
 *
 * @return std::vector<run_summary> What the runs of each budget do, from
 * the smallest budget to the one that holds everything in a run.
 */
std::vector<run_summary> sweep_budgets(const slice_matching_layout_plan &plan)
{
	const auto whole = make_layout(plan);
	REQUIRE( whole.get_runs().size() == 1 );
	const auto whole_bytes = whole.get_scratch_sizes().get_run_bytes();
	const auto output_count =
		whole.get_count(slice_matching_group::pairing) /
		whole.get_reduced_count(slice_matching_group::pairing) *
		whole.get_count(slice_matching_group::columns) /
		whole.get_reduced_count(slice_matching_group::columns) *
		whole.get_count(slice_matching_group::images) /
		whole.get_reduced_count(slice_matching_group::images) *
		whole.get_count(slice_matching_group::shifts) /
		whole.get_reduced_count(slice_matching_group::shifts);
	const auto least_columns = std::min<std::int64_t>(
		whole.get_count(slice_matching_group::columns),
		whole.get_tile().columns
	);

	std::vector<run_summary> result;
	const std::size_t step_count = 256;
	for (std::size_t step = 0; step <= step_count; ++step)
	{
		const auto budget =
			step == step_count ? whole_bytes : whole_bytes / step_count * step;
		const auto layout = make_layout(plan, budget);
		const auto summary = check_runs(layout);
		const auto &sizes = layout.get_scratch_sizes();

		const auto is_least =
			summary.pairing_count == 1 &&
			summary.column_count == least_columns &&
			summary.row_group_count == 1;
		CHECK( (sizes.get_run_bytes() <= budget || is_least) );
		CHECK( layout.accumulates() == summary.splits_element );
		CHECK(
			sizes.sums ==
			(layout.accumulates() ? static_cast<std::size_t>(output_count) * 8 : 0)
		);
		result.push_back(summary);
	}
	CHECK( result.back().count == 1 );
	return result;
}

} // anonymous namespace

TEST_CASE(
	"slice_matching_layout should make the orientations the columns and "
	"the images and shifts the rows when the images share the orientations",
	"[slice_matching_layout]"
)
{
	// Three images, five orientations, four shifts.
	const auto plan = make_plan({{
		{ 3, 5, 4 }, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, { 3, 1, 1 }, {}
	}});

	const auto layout = make_layout(plan);

	CHECK( layout.get_count(slice_matching_group::pairing) == 1 );
	CHECK( layout.get_count(slice_matching_group::columns) == 5 );
	CHECK( layout.get_count(slice_matching_group::images) == 3 );
	CHECK( layout.get_count(slice_matching_group::shifts) == 4 );
	CHECK( layout.get_reduced_count(slice_matching_group::pairing) == 1 );
	CHECK( layout.get_reduced_count(slice_matching_group::columns) == 1 );
	CHECK( layout.get_reduced_count(slice_matching_group::images) == 1 );
	CHECK( layout.get_reduced_count(slice_matching_group::shifts) == 1 );
	CHECK( layout.get_offsets().size() == (1 + 5 + 3 + 4) * 12 );

	CHECK(
		get_row(layout, slice_matching_group::pairing, 0) ==
		row({ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 })
	);
	CHECK(
		get_row(layout, slice_matching_group::columns, 2) ==
		row({ 8, 8, 8, 0, 0, 0, 0, 0, 0, 24, 0, 0 })
	);
	CHECK(
		get_row(layout, slice_matching_group::images, 2) ==
		row({ 40, 40, 40, 0, 0, 80, 8, 0, 0, 0, 0, 0 })
	);
	CHECK(
		get_row(layout, slice_matching_group::shifts, 3) ==
		row({ 3, 3, 3, 0, 0, 0, 0, 0, 6, 0, 0, 0 })
	);
	CHECK_FALSE( layout.has_row_phases() );
	CHECK( layout.get_radial_count() == 1 );
	CHECK( layout.get_volume_count() == 1 );
}

TEST_CASE(
	"slice_matching_layout should pair each image with its orientations "
	"when a transform and an image step along the same axis",
	"[slice_matching_layout]"
)
{
	// Four images with an orientation and radial weights each, two shifts.
	const auto plan = make_plan({{
		{ 4, 2 }, { 4, 1 }, {}, { 4, 1 }, { 2 }, { 4, 1 }, { 4, 1 }
	}});

	const auto layout = make_layout(plan);

	CHECK( layout.get_count(slice_matching_group::pairing) == 4 );
	CHECK( layout.get_count(slice_matching_group::columns) == 1 );
	CHECK( layout.get_count(slice_matching_group::images) == 1 );
	CHECK( layout.get_count(slice_matching_group::shifts) == 2 );
	CHECK(
		get_row(layout, slice_matching_group::pairing, 3) ==
		row({ 6, 6, 6, 0, 0, 120, 12, 15, 0, 36, 0, 3 })
	);
	CHECK(
		get_row(layout, slice_matching_group::shifts, 1) ==
		row({ 1, 1, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0 })
	);
	CHECK_FALSE( layout.has_row_phases() );
	CHECK( layout.get_radial_count() == 4 );
	CHECK( layout.get_row_group_images() == 1 );
	CHECK( layout.get_row_group_count() == 1 );
}

TEST_CASE(
	"slice_matching_layout should give each row its phases when the "
	"shifts step along an axis of the pairing or of the images",
	"[slice_matching_layout]"
)
{
	SECTION( "along the pairing" )
	{
		const auto plan = make_plan({{
			{ 4, 2 }, { 4, 1 }, {}, { 4, 1 }, { 4, 2 }, { 4, 1 }, {}
		}});

		const auto layout = make_layout(plan);

		CHECK( layout.has_row_phases() );
		CHECK(
			get_row(layout, slice_matching_group::pairing, 1) ==
			row({ 2, 2, 2, 0, 0, 40, 4, 0, 4, 12, 0, 0 })
		);
	}

	SECTION( "along the images" )
	{
		const auto plan = make_plan({{
			{ 3, 5, 2 }, { 3, 1, 1 }, {}, { 5, 1 }, { 3, 1, 2 }, {}, {}
		}});

		const auto layout = make_layout(plan);

		CHECK( layout.has_row_phases() );
		CHECK(
			get_row(layout, slice_matching_group::images, 1) ==
			row({ 10, 10, 10, 0, 0, 40, 0, 0, 4, 0, 0, 0 })
		);
	}
}

TEST_CASE(
	"slice_matching_layout should count the kept axes of a group before "
	"its reduced ones",
	"[slice_matching_layout]"
)
{
	// Two particles of three tilts each, two classes with their own radial
	// weights, six orientations and three shifts. The scores keep the
	// particles and the shifts.
	const auto plan = make_plan({{
		{ 2, 1, 1, 1, 3 },
		{ 2, 3, 1, 1, 1 },
		{ 2, 1, 1 },
		{ 6, 1 },
		{ 3 },
		{ 2, 3, 1, 1, 1 },
		{ 2, 1, 1 }
	}});

	const auto layout = make_layout(plan);

	CHECK( layout.get_count(slice_matching_group::pairing) == 2 );
	CHECK( layout.get_reduced_count(slice_matching_group::pairing) == 2 );
	CHECK( layout.get_count(slice_matching_group::columns) == 6 );
	CHECK( layout.get_reduced_count(slice_matching_group::columns) == 6 );
	CHECK( layout.get_count(slice_matching_group::images) == 6 );
	CHECK( layout.get_reduced_count(slice_matching_group::images) == 3 );
	CHECK( layout.get_count(slice_matching_group::shifts) == 3 );
	CHECK( layout.get_reduced_count(slice_matching_group::shifts) == 1 );

	CHECK(
		get_row(layout, slice_matching_group::pairing, 1) ==
		row({ 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 1, 1 })
	);
	CHECK(
		get_row(layout, slice_matching_group::columns, 4) ==
		row({ 0, 0, 0, 0, 0, 0, 0, 0, 0, 48, 0, 0 })
	);
	// The second tilt of the second particle.
	CHECK(
		get_row(layout, slice_matching_group::images, 4) ==
		row({ 3, 3, 3, 0, 0, 160, 16, 0, 0, 0, 0, 0 })
	);
	CHECK(
		get_row(layout, slice_matching_group::shifts, 2) ==
		row({ 2, 2, 2, 0, 0, 0, 0, 0, 4, 0, 0, 0 })
	);
	CHECK( layout.get_volume_count() == 2 );
	CHECK( layout.get_radial_count() == 2 );
}

TEST_CASE(
	"slice_matching_layout should carry where each operand starts in the "
	"rows of the pairing",
	"[slice_matching_layout]"
)
{
	// The scores to add to are read backwards.
	const std::array<std::size_t, 1> extents = {{ 3 }};
	const std::array<std::ptrdiff_t, 1> strides = {{ -1 }};
	const operand_descriptor prior(
		strided_layout::make_custom_layout(
			make_span(extents), make_span(strides), 2
		),
		numerical_type::float32,
		nullptr
	);
	const auto plan = make_plan({{ { 3 }, { 3 }, {}, {}, {}, { 3 }, {} }}, &prior);

	const auto layout = make_layout(plan);

	CHECK(
		get_row(layout, slice_matching_group::pairing, 0) ==
		row({ 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 })
	);
	CHECK(
		get_row(layout, slice_matching_group::images, 1) ==
		row({ -1, -1, 1, 0, 0, 40, 4, 0, 0, 0, 0, 0 })
	);
}

TEST_CASE(
	"slice_matching_layout should take the smallest tile with a row per "
	"shift and fill its rows with images",
	"[slice_matching_layout]"
)
{
	const auto make = [] (std::size_t image_count, std::size_t shift_count)
	{
		const auto plan = make_plan({{
			{ image_count, 5, shift_count },
			{ image_count, 1, 1 },
			{},
			{ 5, 1 },
			{ shift_count },
			{},
			{}
		}});
		return make_layout(plan);
	};

	SECTION( "fewer shifts than the rows of the smallest" )
	{
		const auto layout = make(7, 3);

		CHECK( layout.get_tile().rows == 8 );
		CHECK( layout.get_tile().columns == 128 );
		CHECK( layout.get_image_span() == 7 );
		CHECK( layout.get_row_group_images() == 2 );
		CHECK( layout.get_row_group_count() == 4 );
		CHECK( layout.get_first_image(0) == 0 );
		CHECK( layout.get_first_image(3) == 6 );
		CHECK( layout.get_first_image(4) == 7 );
	}

	SECTION( "as many shifts as the rows of one" )
	{
		const auto layout = make(3, 32);

		CHECK( layout.get_tile().rows == 32 );
		CHECK( layout.get_row_group_images() == 1 );
		CHECK( layout.get_row_group_count() == 3 );
	}

	SECTION( "between two" )
	{
		const auto layout = make(3, 33);

		CHECK( layout.get_tile().rows == 128 );
		CHECK( layout.get_tile().columns == 64 );
		CHECK( layout.get_row_group_images() == 3 );
		CHECK( layout.get_row_group_count() == 1 );
	}

	SECTION( "more shifts than the rows of the largest" )
	{
		const auto layout = make(3, 200);

		CHECK( layout.get_tile().rows == 128 );
		CHECK( layout.get_row_group_images() == 1 );
		CHECK( layout.get_row_group_count() == 3 );
	}

	SECTION( "a single image" )
	{
		const auto layout = make(1, 1);

		CHECK( layout.get_tile().rows == 8 );
		CHECK( layout.get_row_group_images() == 1 );
		CHECK( layout.get_row_group_count() == 1 );
	}
}

TEST_CASE(
	"slice_matching_layout should keep a row group among the images of a "
	"kept element when images are reduced",
	"[slice_matching_layout]"
)
{
	// Two particles of three tilts each, three shifts.
	const auto plan = make_plan({{
		{ 2, 1, 3 }, { 2, 3, 1 }, {}, {}, { 3 }, {}, {}
	}});

	const auto layout = make_layout(plan);

	CHECK( layout.get_image_span() == 3 );
	CHECK( layout.get_row_group_images() == 2 );
	CHECK( layout.get_row_group_count() == 4 );
	CHECK( layout.get_first_image(0) == 0 );
	CHECK( layout.get_first_image(1) == 2 );
	CHECK( layout.get_first_image(2) == 3 );
	CHECK( layout.get_first_image(3) == 5 );
	CHECK( layout.get_first_image(4) == 6 );
}

TEST_CASE(
	"slice_matching_layout should cut the samples of a slice in parts of "
	"the length given",
	"[slice_matching_layout]"
)
{
	const auto plan = make_plan({{ { 3 }, { 3 }, {}, {}, {}, {}, {} }});
	const auto sample_count =
		static_cast<std::int64_t>(count_slice_samples(slice_extent));

	const auto layout = make_layout(plan);

	REQUIRE( sample_count % 16 != 0 );
	CHECK( layout.get_sample_count() == sample_count );
	CHECK( layout.get_padded_sample_count() == (sample_count / 16 + 1) * 16 );
	CHECK( layout.get_part_samples() == 16 );
	CHECK( layout.get_part_count() == sample_count / 16 + 1 );
}

TEST_CASE(
	"slice_matching_layout should measure the scratch of its largest run",
	"[slice_matching_layout]"
)
{
	// Three images, five orientations, four shifts, in float32.
	const auto plan = make_plan({{
		{ 3, 5, 4 }, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, { 3, 1, 1 }, {}
	}});
	const auto sample_count =
		(count_slice_samples(slice_extent) + 15) / 16 * 16;

	const auto layout = make_layout(plan);
	const auto &sizes = layout.get_scratch_sizes();
	const auto part_count = static_cast<std::size_t>(layout.get_part_count());

	CHECK( sizes.used == 5 );
	CHECK( sizes.slice_states == 5 * 96 );
	CHECK( sizes.slices == 5 * sample_count * 8 );
	CHECK( sizes.row_states == 3 * 64 );
	CHECK( sizes.row_samples == 3 * sample_count * 8 );
	CHECK( sizes.row_weights == 3 * sample_count * 4 );
	CHECK( sizes.row_ends == 3 * 4 );
	CHECK( sizes.phases == 4 * (8 + 5) * 8 );
	CHECK( sizes.live == 3 * 5 );
	CHECK( sizes.flags == 2 * 5 );
	CHECK( sizes.lists == 2 * 5 * 4 );
	CHECK( sizes.counts == 2 * 2 * 4 );
	CHECK( sizes.power_parts == 3 * 5 * part_count * 4 );
	CHECK( sizes.cross_parts == 3 * 4 * 5 * part_count * 4 );
	CHECK( sizes.column_sums == 0 );
	CHECK( sizes.last_shells == 2 * 4 );
	CHECK( sizes.sums == 0 );
	CHECK(
		sizes.get_run_bytes() ==
		sizes.used + sizes.slice_states + sizes.slices + sizes.row_states +
		sizes.row_samples + sizes.row_weights + sizes.row_ends +
		sizes.phases + sizes.live + sizes.flags + sizes.lists +
		sizes.counts + sizes.power_parts + sizes.cross_parts
	);
}

TEST_CASE(
	"slice_matching_layout should measure the scratch of the shells by "
	"their units",
	"[slice_matching_layout]"
)
{
	// Three images, five orientations, four shifts, in float32, with an
	// image of a row group and 5 shells.
	const std::array<slice_matching_tile, 1> shell_tiles = {{ { 1, 1 } }};
	const slice_matching_run_rules shell_rules = {
		make_span(shell_tiles), true, &measure_shell_scratch
	};
	const auto sample_count = static_cast<std::size_t>(
		(count_slice_samples(slice_extent) + 15) / 16 * 16
	);
	const auto measure = [&] (const std::vector<std::size_t> &sums)
	{
		const auto plan = make_plan({{
			sums, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, { 3, 1, 1 }, {}
		}});
		return slice_matching_layout(
			plan, inputs, 4, shell_rules, 16, no_limit
		).get_scratch_sizes();
	};

	SECTION( "sums of each image: a unit an image, folded by nothing" )
	{
		const auto sizes = measure({ 3, 1, 1 });
		CHECK( sizes.lists == 3 * 5 * 4 );
		CHECK( sizes.counts == 3 * 4 );
		CHECK( sizes.marks == 3 * 5 * 4 * 4 );
		CHECK( sizes.mark_sums == 3 * 5 * 8 );
		CHECK( sizes.terms == 3 * sample_count * 2 * 8 );
		CHECK( sizes.unit_shells == 0 );
		CHECK( sizes.live == 0 );
		CHECK( sizes.cross_parts == 0 );
	}
	SECTION( "one sum: the units of the images folded by shell" )
	{
		const auto sizes = measure({});
		CHECK( sizes.terms == 3 * sample_count * 2 * 8 );
		CHECK( sizes.unit_shells == 3 * 2 * 5 * 8 );
	}
	SECTION( "sums of each orientation and shift: a unit each" )
	{
		const auto sizes = measure({ 1, 5, 4 });
		CHECK( sizes.counts == 3 * 5 * 4 * 4 );
		CHECK( sizes.marks == 3 * 5 * 4 * 1 * 1 * 4 );
		CHECK( sizes.terms == 3 * 5 * 4 * sample_count * 2 * 8 );
		CHECK( sizes.unit_shells == 3 * 5 * 4 * 2 * 5 * 8 );
	}
}

TEST_CASE(
	"slice_matching_layout should hold everything in one run when the "
	"scratch allows",
	"[slice_matching_layout]"
)
{
	const auto plan = make_plan({{
		{ 3, 5, 4 }, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, { 3, 1, 1 }, {}
	}});

	const auto layout = make_layout(plan);

	const auto runs = layout.get_runs();
	REQUIRE( runs.size() == 1 );
	CHECK( runs[0].first_pairing == 0 );
	CHECK( runs[0].pairing_count == 1 );
	CHECK( runs[0].first_column == 0 );
	CHECK( runs[0].column_count == 5 );
	CHECK( runs[0].first_row_group == 0 );
	CHECK( runs[0].row_group_count == 2 );
	CHECK( runs[0].extracts );
	CHECK_FALSE( layout.accumulates() );
}

TEST_CASE(
	"slice_matching_layout should cut the columns between kept elements "
	"where a run holds a whole one",
	"[slice_matching_layout]"
)
{
	// Five images, three kept orientations of two hundred reduced ones
	// each, four shifts.
	const auto plan = make_plan({{
		{ 5, 3, 1, 4 }, { 5, 1, 1, 1 }, {}, { 3, 200, 1 }, { 4 }, {}, {}
	}});

	const auto summaries = sweep_budgets(plan);

	// With no scratch at all, a row group against a tile of columns.
	CHECK( summaries.front().pairing_count == 1 );
	CHECK( summaries.front().column_count == 128 );
	CHECK( summaries.front().row_group_count == 1 );
	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.count > 1 &&
					summary.column_count % 200 == 0 &&
					summary.row_group_count == 3 &&
					!summary.splits_element;
			}
		)
	);
	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.column_count > 128 &&
					summary.column_count < 200 &&
					summary.row_group_count == 3 &&
					summary.splits_element;
			}
		)
	);
	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.column_count == 128 &&
					summary.row_group_count == 2;
			}
		)
	);
}

TEST_CASE(
	"slice_matching_layout should cut the pairing when the columns of an "
	"element of it fit",
	"[slice_matching_layout]"
)
{
	// Forty images with an orientation each, two shifts.
	const auto plan = make_plan({{
		{ 40, 2 }, { 40, 1 }, {}, { 40, 1 }, { 2 }, {}, {}
	}});

	const auto summaries = sweep_budgets(plan);

	CHECK( summaries.front().pairing_count == 1 );
	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.pairing_count > 1 && summary.pairing_count < 40;
			}
		)
	);
	CHECK(
		std::none_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary) { return summary.splits_element; }
		)
	);
}

TEST_CASE(
	"slice_matching_layout should cut the pairing between kept elements "
	"where a run holds a whole one",
	"[slice_matching_layout]"
)
{
	// Five particles of eight tilts, each tilt with an orientation.
	const auto plan = make_plan({{
		{ 5, 1, 2 }, { 5, 8, 1 }, {}, { 5, 8, 1 }, { 2 }, {}, {}
	}});

	const auto summaries = sweep_budgets(plan);

	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.count > 1 &&
					summary.pairing_count % 8 == 0 &&
					!summary.splits_element;
			}
		)
	);
	CHECK(
		std::any_of(
			summaries.begin(),
			summaries.end(),
			[] (const run_summary &summary)
			{
				return summary.pairing_count < 8 && summary.splits_element;
			}
		)
	);
}

TEST_CASE(
	"slice_matching_layout should cut the row groups when a tile of "
	"columns does not fit with every row",
	"[slice_matching_layout]"
)
{
	SECTION( "anywhere when images are kept" )
	{
		// Twenty images against one slice, three shifts.
		const auto plan = make_plan({{
			{ 20, 3 }, { 20, 1 }, {}, {}, { 3 }, {}, {}
		}});

		const auto summaries = sweep_budgets(plan);

		CHECK( summaries.front().row_group_count == 1 );
		CHECK(
			std::any_of(
				summaries.begin(),
				summaries.end(),
				[] (const run_summary &summary)
				{
					return summary.row_group_count > 1 &&
						summary.row_group_count < 10;
				}
			)
		);
		CHECK(
			std::none_of(
				summaries.begin(),
				summaries.end(),
				[] (const run_summary &summary)
				{
					return summary.splits_element;
				}
			)
		);
	}

	SECTION( "between kept images where a run holds a whole one" )
	{
		// Five particles of seven tilts against one slice, three shifts:
		// four row groups a particle.
		const auto plan = make_plan({{
			{ 5, 1, 3 }, { 5, 7, 1 }, {}, {}, { 3 }, {}, {}
		}});

		const auto summaries = sweep_budgets(plan);

		CHECK(
			std::any_of(
				summaries.begin(),
				summaries.end(),
				[] (const run_summary &summary)
				{
					return summary.count > 1 &&
						summary.row_group_count % 4 == 0 &&
						!summary.splits_element;
				}
			)
		);
		CHECK(
			std::any_of(
				summaries.begin(),
				summaries.end(),
				[] (const run_summary &summary)
				{
					return summary.row_group_count < 4 &&
						summary.splits_element;
				}
			)
		);
	}
}

TEST_CASE(
	"slice_matching_layout should keep the sums of the rows of each slice "
	"when the slices are reduced",
	"[slice_matching_layout]"
)
{
	SECTION( "with rows reduced too" )
	{
		// Two particles of three tilts, six reduced orientations, three
		// kept shifts.
		const auto plan = make_plan({{
			{ 2, 1, 1, 3 }, { 2, 3, 1, 1 }, {}, { 6, 1 }, { 3 }, {}, {}
		}});

		const auto layout = make_layout(plan);

		// A sum per kept element and reduced column.
		CHECK( layout.get_scratch_sizes().column_sums == 6 * 2 * 3 * 8 );
	}

	SECTION( "with every row kept" )
	{
		// Three images, five reduced orientations, four shifts.
		const auto plan = make_plan({{
			{ 3, 1, 4 }, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, {}, {}
		}});

		const auto layout = make_layout(plan);

		CHECK( layout.get_scratch_sizes().column_sums == 5 * 3 * 4 * 8 );
	}
}

TEST_CASE(
	"slice_matching_layout should refuse a matching without a tile or "
	"with parts that are not whole strides",
	"[slice_matching_layout]"
)
{
	const auto plan = make_plan({{ { 3 }, { 3 }, {}, {}, {}, {}, {} }});

	CHECK_THROWS_AS(
		slice_matching_layout(
			plan,
			inputs,
			4,
			{
				span<const slice_matching_tile>(),
				false,
				&measure_likelihood_scratch
			},
			16,
			no_limit
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		slice_matching_layout(plan, inputs, 4, score_rules, 0, no_limit),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		slice_matching_layout(plan, inputs, 4, score_rules, 24, no_limit),
		std::invalid_argument
	);
}

TEST_CASE(
	"slice_matching_layout should have no run and keep the sums when an "
	"axis the scores sum has no element",
	"[slice_matching_layout]"
)
{
	SECTION( "of the transforms" )
	{
		const auto plan = make_plan({{
			{ 3, 1, 4 }, { 3, 1, 1 }, {}, { 0, 1 }, { 4 }, { 3, 1, 1 }, {}
		}});

		const auto layout = make_layout(plan);

		CHECK( layout.get_runs().empty() );
		CHECK( layout.accumulates() );
		CHECK( layout.get_scratch_sizes().sums == 3 * 4 * 8 );
		CHECK( layout.get_scratch_sizes().get_run_bytes() == 0 );
		CHECK( layout.get_scratch_sizes().last_shells == 0 );
		CHECK( layout.get_count(slice_matching_group::pairing) == 1 );
		CHECK( layout.get_count(slice_matching_group::columns) == 1 );
		CHECK( layout.get_reduced_count(slice_matching_group::columns) == 1 );
		CHECK( layout.get_count(slice_matching_group::images) == 3 );
		CHECK( layout.get_count(slice_matching_group::shifts) == 4 );
	}

	SECTION( "of the images" )
	{
		const auto plan = make_plan({{
			{ 1, 5, 4 }, { 0, 1, 1 }, {}, { 5, 1 }, { 4 }, { 0, 1, 1 }, {}
		}});

		const auto layout = make_layout(plan);

		CHECK( layout.get_runs().empty() );
		CHECK( layout.accumulates() );
		CHECK( layout.get_scratch_sizes().sums == 5 * 4 * 8 );
		CHECK( layout.get_count(slice_matching_group::pairing) == 1 );
		CHECK( layout.get_count(slice_matching_group::columns) == 5 );
		CHECK( layout.get_count(slice_matching_group::images) == 1 );
		// The scores of the third orientation.
		CHECK( get_row(layout, slice_matching_group::columns, 2)[0] == 2 * 4 );
	}
}

TEST_CASE(
	"slice_matching_layout should have no run and no sum when an axis of "
	"the scores has no element",
	"[slice_matching_layout]"
)
{
	const auto plan = make_plan({{
		{ 3, 0, 4 }, { 3, 1, 1 }, {}, { 0, 1 }, { 4 }, { 3, 1, 1 }, {}
	}});

	const auto layout = make_layout(plan);

	CHECK( layout.get_runs().empty() );
	CHECK_FALSE( layout.accumulates() );
	CHECK( layout.get_scratch_sizes().sums == 0 );
	CHECK( layout.get_scratch_sizes().get_run_bytes() == 0 );
	CHECK( layout.get_count(slice_matching_group::columns) == 0 );
}

TEST_CASE(
	"slice_matching_layout should step over the reduced elements of a group "
	"along which the marks do not step",
	"[slice_matching_layout]"
)
{
	// Three images, five orientations and four shifts, summed per image.
	const auto plan = make_plan({{
		{ 3, 1, 1 }, { 3, 1, 1 }, {}, { 5, 1 }, { 4 }, { 3, 1, 1 }, {}
	}});

	SECTION( "the scores to add to" )
	{
		const auto layout = make_layout(plan);

		CHECK( layout.get_mark_step(slice_matching_group::pairing) == 1 );
		CHECK( layout.get_mark_step(slice_matching_group::columns) == 5 );
		CHECK( layout.get_mark_step(slice_matching_group::images) == 1 );
		CHECK( layout.get_mark_step(slice_matching_group::shifts) == 4 );
	}

	SECTION( "marks that step along the shifts" )
	{
		auto marked = inputs;
		marked.mark = 4;

		const slice_matching_layout layout(
			plan, marked, 4, score_rules, 16, no_limit
		);

		CHECK( layout.get_mark_step(slice_matching_group::columns) == 5 );
		CHECK( layout.get_mark_step(slice_matching_group::shifts) == 1 );
		// The shift of each hypothesis is its mark.
		CHECK(
			get_row(layout, slice_matching_group::shifts, 3) ==
			row({ 6, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0 })
		);
	}
}
