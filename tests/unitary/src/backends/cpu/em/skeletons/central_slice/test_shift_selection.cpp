// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/joint_layout_build_flags.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using index_list = std::vector<std::size_t>;
using stride_list = std::vector<std::ptrdiff_t>;

const std::size_t marks_position = 0;
const std::size_t shifts_position = 1;

/**
 * @brief Build the layout of a run of shifts: the marks and then the
 * shifts, with offsets of zero.
 */
joint_layout make_run_layout(
	const index_list &run_extents,
	const stride_list &mark_strides,
	const stride_list &shift_strides
)
{
	joint_layout_builder builder;
	builder.set_extents(make_span(run_extents));
	builder.add_operand(make_span(run_extents), make_span(mark_strides), 0);
	builder.add_operand(make_span(run_extents), make_span(shift_strides), 0);
	return builder.build(joint_layout_build_flags());
}

/**
 * @brief Select among the shifts of slices of 4 pixels, laid out as x then
 * y, the ones whose mark is not minus infinity.
 */
shift_selection<float> make_selection(const joint_layout &run_layout)
{
	return shift_selection<float>(
		run_layout,
		4,
		shifts_position,
		1,
		marks_position,
		-std::numeric_limits<float>::infinity()
	);
}

/**
 * @brief Whether the phase factors of a shift of a run are those of the
 * shift (x, y) of an image of 4 pixels.
 */
bool has_phases_of(
	const shift_phases<float> &run_phases,
	std::size_t position,
	double x,
	double y
)
{
	shift_phases<float> expected(4);
	expected.resize(1);
	expected.set_shift(0, x, y);
	return
		std::equal(
			expected.get_x_real(0),
			expected.get_x_real(0) + 3,
			run_phases.get_x_real(position)
		) &&
		std::equal(
			expected.get_x_imaginary(0),
			expected.get_x_imaginary(0) + 3,
			run_phases.get_x_imaginary(position)
		) &&
		std::equal(
			expected.get_y_real(0),
			expected.get_y_real(0) + 4,
			run_phases.get_y_real(position)
		) &&
		std::equal(
			expected.get_y_imaginary(0),
			expected.get_y_imaginary(0) + 4,
			run_phases.get_y_imaginary(position)
		);
}

index_list to_vector(span<const std::size_t> values)
{
	return index_list(values.begin(), values.end());
}

} // anonymous namespace

TEST_CASE(
	"shift_selection should select the shifts whose mark is not the one "
	"that skips a shift",
	"[shift_selection]"
)
{
	const auto skipping = -std::numeric_limits<float>::infinity();
	const auto run_layout = make_run_layout({ 3 }, { 1 }, { 2 });
	const std::vector<float> run = { 0.5f, -1.0f, 9.0f, 9.0f, -0.25f, 1.5f };
	const std::vector<float> marks = {
		std::numeric_limits<float>::quiet_NaN(),
		skipping,
		std::numeric_limits<float>::infinity()
	};
	auto selection = make_selection(run_layout);

	REQUIRE( selection.get_run_size() == 3 );
	CHECK( selection.get_indices().empty() );

	selection.select(run.data(), marks.data());

	CHECK( to_vector(selection.get_indices()) == index_list{ 0, 2 } );
	CHECK( has_phases_of(selection.get_phases(), 0, 0.5, -1.0) );
	CHECK( has_phases_of(selection.get_phases(), 2, -0.25, 1.5) );
}

TEST_CASE(
	"shift_selection should skip a zero of either sign when zero skips a "
	"shift",
	"[shift_selection]"
)
{
	const auto run_layout = make_run_layout({ 4 }, { 1 }, { 2 });
	const std::vector<float> run(8, 0.5f);
	const std::vector<float> marks = {
		0.0f, 2.0f, -0.0f, std::numeric_limits<float>::quiet_NaN()
	};
	shift_selection<float> selection(
		run_layout, 4, shifts_position, 1, marks_position, 0.0f
	);

	selection.select(run.data(), marks.data());

	CHECK( to_vector(selection.get_indices()) == index_list{ 1, 3 } );
}

TEST_CASE(
	"shift_selection should give the marks of the shifts it selected",
	"[shift_selection]"
)
{
	const auto run_layout = make_run_layout({ 4 }, { 3 }, { 2 });
	const std::vector<float> run(8, 0.5f);
	const std::vector<float> marks = {
		0.0f, 9.0f, 9.0f, 2.0f, 9.0f, 9.0f, -0.0f, 9.0f, 9.0f, -1.5f
	};
	shift_selection<float> selection(
		run_layout, 4, shifts_position, 1, marks_position, 0.0f
	);

	CHECK( selection.get_marks().empty() );

	selection.select(run.data(), marks.data());

	CHECK( to_vector(selection.get_indices()) == index_list{ 1, 3 } );
	REQUIRE( selection.get_marks().size() == 2 );
	CHECK( selection.get_marks()[0] == 2.0f );
	CHECK( selection.get_marks()[1] == -1.5f );

	const std::vector<float> none(10, 0.0f);
	selection.select(run.data(), none.data());

	CHECK( selection.get_marks().empty() );
}

TEST_CASE(
	"shift_selection should select no shift when every mark skips its "
	"shift",
	"[shift_selection]"
)
{
	const auto run_layout = make_run_layout({ 3 }, { 1 }, { 2 });
	const std::vector<float> run(6, 0.5f);
	const std::vector<float> marks(
		3, -std::numeric_limits<float>::infinity()
	);
	auto selection = make_selection(run_layout);
	selection.select(run.data(), std::vector<float>(3, 0.0f).data());

	selection.select(run.data(), marks.data());

	CHECK( selection.get_indices().empty() );
}

TEST_CASE(
	"shift_selection should tell whether a selection would list a shift, "
	"without selecting",
	"[shift_selection]"
)
{
	const auto skipping = -std::numeric_limits<float>::infinity();
	const auto run_layout = make_run_layout({ 3 }, { 2 }, { 2 });
	const std::vector<float> run(6, 0.5f);
	const std::vector<float> dead = { skipping, 1, skipping, 1, skipping };
	const std::vector<float> live = { skipping, 1, skipping, 1, 0.0f };
	auto selection = make_selection(run_layout);
	selection.select(run.data(), dead.data());

	CHECK_FALSE( selection.selects_any(dead.data()) );
	CHECK( selection.selects_any(live.data()) );
	CHECK( selection.selects_any(live.data() + 4) );
	CHECK( selection.get_indices().empty() );
}

TEST_CASE(
	"shift_selection should take a layout without axes as a run of one "
	"shift",
	"[shift_selection]"
)
{
	const auto run_layout =
		make_run_layout(index_list(), stride_list(), stride_list());
	const std::vector<float> run = { 2.0f, 0.0f };
	const float mark = 0.0f;
	auto selection = make_selection(run_layout);

	selection.select(run.data(), &mark);

	REQUIRE( selection.get_run_size() == 1 );
	CHECK( to_vector(selection.get_indices()) == index_list{ 0 } );
	CHECK( selection.get_offset(0, marks_position) == 0 );
	CHECK( has_phases_of(selection.get_phases(), 0, 2.0, 0.0) );
}

TEST_CASE(
	"shift_selection should give the offset of every operand at every "
	"shift of the run",
	"[shift_selection]"
)
{
	// A run over two axes, the first one fastest: the marks repeat along
	// the second and the shifts along the first.
	const auto run_layout = make_run_layout({ 3, 2 }, { 5, 0 }, { 0, 2 });
	const auto selection = make_selection(run_layout);

	REQUIRE( selection.get_run_size() == 6 );
	for (std::size_t shift = 0; shift < 6; ++shift)
	{
		INFO( "shift " << shift );
		CHECK(
			selection.get_offset(shift, marks_position) ==
			static_cast<std::ptrdiff_t>(5 * (shift % 3))
		);
		CHECK(
			selection.get_offset(shift, shifts_position) ==
			static_cast<std::ptrdiff_t>(2 * (shift / 3))
		);
	}
}

TEST_CASE(
	"shift_selection should read shifts and marks through their strides",
	"[shift_selection]"
)
{
	// The shift k is at 9 - 4 k, with its y two elements after its x, and
	// its mark at 1 + 2 k.
	const auto run_layout = make_run_layout({ 3 }, { 2 }, { -4 });
	const std::vector<float> run = {
		7, -0.25f, 7, 1.5f, 7, 2.0f, 7, 0.0f, 7, 0.5f, 7, -1.0f
	};
	const auto skipping = -std::numeric_limits<float>::infinity();
	const std::vector<float> marks = {
		skipping, 0, skipping, skipping, skipping, 0
	};
	shift_selection<float> selection(
		run_layout, 4, shifts_position, 2, marks_position, skipping
	);

	selection.select(run.data() + 9, marks.data() + 1);

	CHECK( to_vector(selection.get_indices()) == index_list{ 0, 2 } );
	CHECK( selection.get_offset(2, marks_position) == 4 );
	CHECK( selection.get_offset(2, shifts_position) == -8 );
	CHECK( has_phases_of(selection.get_phases(), 0, 0.5, -1.0) );
	CHECK( has_phases_of(selection.get_phases(), 2, -0.25, 1.5) );
}

TEST_CASE(
	"shift_selection should fill the phase factors of a shift when it "
	"first selects it and keep them until it reads another run",
	"[shift_selection]"
)
{
	const auto skipping = -std::numeric_limits<float>::infinity();
	const auto run_layout = make_run_layout({ 2 }, { 1 }, { 2 });
	std::vector<float> run = { 0.5f, -1.0f, 2.0f, 0.25f };
	const std::vector<float> other_run = { 1.0f, 1.0f, -2.0f, 0.75f };
	const std::vector<float> first_only = { 0.0f, skipping };
	const std::vector<float> both = { 0.0f, 0.0f };
	auto selection = make_selection(run_layout);
	selection.select(run.data(), first_only.data());
	run = { 3.0f, 3.0f, -1.5f, 0.5f };

	SECTION( "the same run again" )
	{
		selection.select(run.data(), both.data());

		CHECK( has_phases_of(selection.get_phases(), 0, 0.5, -1.0) );
		CHECK( has_phases_of(selection.get_phases(), 1, -1.5, 0.5) );
	}

	SECTION( "another run" )
	{
		selection.select(other_run.data(), both.data());

		CHECK( has_phases_of(selection.get_phases(), 0, 1.0, 1.0) );
		CHECK( has_phases_of(selection.get_phases(), 1, -2.0, 0.75) );
	}

	SECTION( "another run and back" )
	{
		selection.select(other_run.data(), both.data());
		selection.select(run.data(), both.data());

		CHECK( has_phases_of(selection.get_phases(), 0, 3.0, 3.0) );
		CHECK( has_phases_of(selection.get_phases(), 1, -1.5, 0.5) );
	}
}
