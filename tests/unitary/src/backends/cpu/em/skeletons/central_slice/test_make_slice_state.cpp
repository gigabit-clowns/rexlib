// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/make_slice_state.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/programs/reconstruction/insert_weighted_slices/spectrum_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/span.hpp>

#include "fixtures/slice_insertion_cases.hpp"

#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"make_slice_state should place the state inputs of the policy at the "
	"offsets of the slice",
	"[make_slice_state]"
)
{
	const std::size_t n = 6;
	const std::size_t h = n / 2 + 1;
	const auto data =
		make_table<double>(insertion_variant::weighted, n, 12, 3);
	const insertion_operands<double> operands(data, false);
	const std::vector<std::size_t> ranks = { 3, 3, 2, 2, 2, 1, 0, 1 };
	const std::array<std::size_t, 2> shift_inputs = {{
		spectrum_weight::shift_index, spectrum_weight::weight_index
	}};
	const slice_insertion_layout_plan plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		spectrum_weight::transform_index,
		make_span(shift_inputs)
	);
	const auto inputs = std::make_tuple(
		data.get_numerator().data(),
		data.get_denominator().data(),
		data.get_slices().data(),
		data.get_extra().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_weights().data(),
		data.get_radial().data()
	);
	// The second image at the third transform.
	const std::vector<std::ptrdiff_t> offsets = {
		0,
		0,
		static_cast<std::ptrdiff_t>(n * h),
		static_cast<std::ptrdiff_t>(n * h),
		24,
		0,
		0,
		static_cast<std::ptrdiff_t>(h)
	};

	const auto state = make_slice_state<double, spectrum_weight>(
		spectrum_weight::parameters_type(),
		plan,
		inputs,
		make_span(offsets)
	);

	CHECK( state.get_weight(0, 0) == data.get_extra()[n * h] );
	CHECK( state.get_weight(2, 3) == data.get_extra()[n * h + 2 * h + 3] );
	CHECK( state.get_weight(5, 1) == data.get_extra()[n * h + 5 * h + 1] );
}

TEST_CASE(
	"make_slice_state should make the state of a policy that reads no "
	"input",
	"[make_slice_state]"
)
{
	const std::size_t n = 6;
	const auto data = make_batch<double>(insertion_variant::plain, n, 12, 5);
	const insertion_operands<double> operands(data, false);
	const std::vector<std::size_t> ranks = { 3, 3, 2, 2, 1, 0, 1 };
	const std::array<std::size_t, 2> shift_inputs = {{
		unit_weight::shift_index, unit_weight::weight_index
	}};
	const slice_insertion_layout_plan plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		unit_weight::transform_index,
		make_span(shift_inputs)
	);
	const auto inputs = std::make_tuple(
		data.get_numerator().data(),
		data.get_denominator().data(),
		data.get_slices().data(),
		data.get_transforms().data(),
		data.get_shifts().data(),
		data.get_weights().data(),
		data.get_radial().data()
	);
	const std::vector<std::ptrdiff_t> offsets(7, 0);

	const auto state = make_slice_state<double, unit_weight>(
		unit_weight::parameters_type(),
		plan,
		inputs,
		make_span(offsets)
	);

	std::vector<double> numerator_weights(2, 0.0);
	std::vector<double> denominator_weights(2, 0.0);
	unit_weight::fill(
		state,
		0,
		0.0,
		0,
		2,
		numerator_weights.data(),
		denominator_weights.data()
	);
	CHECK( numerator_weights == std::vector<double>{ 1, 1 } );
	CHECK( denominator_weights == std::vector<double>{ 1, 1 } );
}
