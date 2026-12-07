// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_shifts.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const std::array<std::size_t, 7> matching_core_ranks = {{
	0, 2, 3, 2, 1, 1, 1
}};

operand_descriptor describe_layout(const strided_layout &operand_layout)
{
	return operand_descriptor(operand_layout, numerical_type::float32, nullptr);
}

operand_descriptor describe(const std::vector<std::size_t> &extents)
{
	return describe_layout(
		strided_layout::make_contiguous_layout(make_span(extents))
	);
}

using index_list = std::vector<std::size_t>;

/**
 * @brief Plan a matching of one image of 4 pixels against one slice.
 *
 * @param score_descriptor The scores.
 * @param shift_descriptor The shifts.
 */
slice_matching_layout_plan make_shift_plan(
	const operand_descriptor &score_descriptor,
	const operand_descriptor &shift_descriptor
)
{
	const std::vector<operand_descriptor> input_descriptors = {
		score_descriptor,
		describe({ 4, 3 }),
		describe({ 8, 8, 5 }),
		describe({ 3, 4 }),
		shift_descriptor,
		describe({ 4 }),
		describe({ 3 })
	};
	const std::array<operand_descriptor, 1> output_descriptors = {{
		score_descriptor
	}};
	return slice_matching_layout_plan(
		make_span(output_descriptors),
		make_span(input_descriptors),
		make_span(matching_core_ranks)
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
	"slice_matching_shifts should select the shifts whose score is not "
	"minus infinity",
	"[slice_matching_shifts]"
)
{
	const auto masked = -std::numeric_limits<float>::infinity();
	const auto plan = make_shift_plan(describe({ 3 }), describe({ 3, 2 }));
	const std::vector<float> run = { 0.5f, -1.0f, 9.0f, 9.0f, -0.25f, 1.5f };
	const std::vector<float> priors = {
		std::numeric_limits<float>::quiet_NaN(),
		masked,
		std::numeric_limits<float>::infinity()
	};
	slice_matching_shifts<float> shifts(plan);

	REQUIRE( shifts.get_run_size() == 3 );
	CHECK( shifts.get_indices().empty() );

	shifts.select(run.data(), priors.data(), 6);

	CHECK( to_vector(shifts.get_indices()) == index_list{ 0, 2 } );
	CHECK( to_vector(shifts.get_elements()) == index_list{ 6, 8 } );
	CHECK( has_phases_of(shifts.get_phases(), 0, 0.5, -1.0) );
	CHECK( has_phases_of(shifts.get_phases(), 2, -0.25, 1.5) );
}

TEST_CASE(
	"slice_matching_shifts should select no shift when every score is "
	"minus infinity",
	"[slice_matching_shifts]"
)
{
	const auto plan = make_shift_plan(describe({ 3 }), describe({ 3, 2 }));
	const std::vector<float> run(6, 0.5f);
	const std::vector<float> priors(
		3, -std::numeric_limits<float>::infinity()
	);
	slice_matching_shifts<float> shifts(plan);
	shifts.select(run.data(), std::vector<float>(3, 0.0f).data(), 0);

	shifts.select(run.data(), priors.data(), 0);

	CHECK( shifts.get_indices().empty() );
	CHECK( shifts.get_elements().empty() );
}

TEST_CASE(
	"slice_matching_shifts should add every shift to one sum when the "
	"scores have no axis of shifts",
	"[slice_matching_shifts]"
)
{
	const auto plan = make_shift_plan(
		describe(index_list()), describe({ 3, 2 })
	);
	const std::vector<float> run = { 0.5f, -1.0f, 2.0f, 0.0f, -0.25f, 1.5f };
	const float prior = 0.0f;
	slice_matching_shifts<float> shifts(plan);

	shifts.select(run.data(), &prior, 4);

	CHECK( to_vector(shifts.get_indices()) == index_list{ 0, 1, 2 } );
	CHECK( to_vector(shifts.get_elements()) == index_list{ 4, 4, 4 } );
	CHECK( has_phases_of(shifts.get_phases(), 1, 2.0, 0.0) );
}

TEST_CASE(
	"slice_matching_shifts should read shifts and scores through their "
	"strides",
	"[slice_matching_shifts]"
)
{
	const std::array<std::size_t, 2> shift_extents = {{ 3, 2 }};
	const std::array<std::ptrdiff_t, 2> shift_strides = {{ -4, 2 }};
	const std::array<std::size_t, 1> score_extents = {{ 3 }};
	const std::array<std::ptrdiff_t, 1> score_strides = {{ 2 }};
	const auto plan = make_shift_plan(
		describe_layout(
			strided_layout::make_custom_layout(
				make_span(score_extents), make_span(score_strides), 1
			)
		),
		describe_layout(
			strided_layout::make_custom_layout(
				make_span(shift_extents), make_span(shift_strides), 9
			)
		)
	);
	// The shift k is at 9 - 4 k, with its y two elements after its x.
	const std::vector<float> run = {
		7, -0.25f, 7, 1.5f, 7, 2.0f, 7, 0.0f, 7, 0.5f, 7, -1.0f
	};
	const auto masked = -std::numeric_limits<float>::infinity();
	const std::vector<float> priors = { masked, 0, masked, masked, masked, 0 };
	slice_matching_shifts<float> shifts(plan);

	shifts.select(run.data() + 9, priors.data() + 1, 0);

	CHECK( to_vector(shifts.get_indices()) == index_list{ 0, 2 } );
	CHECK( to_vector(shifts.get_elements()) == index_list{ 0, 2 } );
	CHECK( has_phases_of(shifts.get_phases(), 0, 0.5, -1.0) );
	CHECK( has_phases_of(shifts.get_phases(), 2, -0.25, 1.5) );
}

TEST_CASE(
	"slice_matching_shifts should fill the phase factors of a shift when "
	"it first selects it and keep them until it reads another run",
	"[slice_matching_shifts]"
)
{
	const auto masked = -std::numeric_limits<float>::infinity();
	const auto plan = make_shift_plan(describe({ 2 }), describe({ 2, 2 }));
	std::vector<float> run = { 0.5f, -1.0f, 2.0f, 0.25f };
	const std::vector<float> other_run = { 1.0f, 1.0f, -2.0f, 0.75f };
	const std::vector<float> first_only = { 0.0f, masked };
	const std::vector<float> both = { 0.0f, 0.0f };
	slice_matching_shifts<float> shifts(plan);
	shifts.select(run.data(), first_only.data(), 0);
	run = { 3.0f, 3.0f, -1.5f, 0.5f };

	SECTION( "the same run again" )
	{
		shifts.select(run.data(), both.data(), 0);

		CHECK( has_phases_of(shifts.get_phases(), 0, 0.5, -1.0) );
		CHECK( has_phases_of(shifts.get_phases(), 1, -1.5, 0.5) );
	}

	SECTION( "another run" )
	{
		shifts.select(other_run.data(), both.data(), 0);

		CHECK( has_phases_of(shifts.get_phases(), 0, 1.0, 1.0) );
		CHECK( has_phases_of(shifts.get_phases(), 1, -2.0, 0.75) );
	}

	SECTION( "another run and back" )
	{
		shifts.select(other_run.data(), both.data(), 0);
		shifts.select(run.data(), both.data(), 0);

		CHECK( has_phases_of(shifts.get_phases(), 0, 3.0, 3.0) );
		CHECK( has_phases_of(shifts.get_phases(), 1, -1.5, 0.5) );
	}
}
