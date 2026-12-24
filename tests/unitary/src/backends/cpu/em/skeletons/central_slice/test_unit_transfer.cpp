// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/unit_transfer.hpp>

#include <rexlib/em/ops/alignment/match_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"unit_transfer should name the table and the reader of its image, and "
	"read no input",
	"[unit_transfer]"
)
{
	STATIC_CHECK(
		std::is_same<
			unit_transfer::table_type<float>,
			unit_transfer_table<float>
		>::value
	);
	STATIC_CHECK(
		std::is_same<
			unit_transfer::reader_type<float>,
			unit_transfer_reader<float>
		>::value
	);
	STATIC_CHECK_FALSE( unit_transfer::has_input_type::value );
}

TEST_CASE(
	"unit_transfer should make the image of the extent of a call",
	"[unit_transfer]"
)
{
	const auto parameters = unit_transfer::make_parameters(
		em::match_slices_likelihood_operation(em::gridding_window::linear()),
		5
	);

	const auto table = unit_transfer::make_table<float>(
		parameters,
		slice_disc(5, 1),
		slice_matching_tuning(0, 0, 0),
		loop_schedule()
	);

	CHECK(
		std::vector<float>(table.get_image(), table.get_image() + 15) ==
		std::vector<float>(15, 1.0F)
	);
}
