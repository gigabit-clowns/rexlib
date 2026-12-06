// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_slices/unit_weight.hpp>

#include <type_traits>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"unit_weight should name the transforms and the radial weights of "
	"insert_slices",
	"[unit_weight]"
)
{
	STATIC_CHECK( unit_weight::transform_index == 3 );
	STATIC_CHECK( unit_weight::shift_index == 4 );
	STATIC_CHECK( unit_weight::weight_index == 5 );
	STATIC_CHECK( unit_weight::radial_index == 6 );
	STATIC_CHECK(
		std::is_same<
			unit_weight::state_input_indices_type,
			std::index_sequence<>
		>::value
	);
}

TEST_CASE(
	"unit_weight should fill every weight with 1",
	"[unit_weight]"
)
{
	const unit_weight::slice_state<float> state(
		unit_weight::make_parameters(
			em::insert_slices_operation(em::gridding_window::linear()),
			8
		)
	);
	std::vector<float> numerator(5, 0.0f);
	std::vector<float> denominator(5, 0.0f);

	unit_weight::fill(
		state, 2, -1.0, 3, 4, numerator.data(), denominator.data()
	);

	CHECK( numerator == std::vector<float>{ 1, 1, 1, 1, 0 } );
	CHECK( denominator == std::vector<float>{ 1, 1, 1, 1, 0 } );
}
