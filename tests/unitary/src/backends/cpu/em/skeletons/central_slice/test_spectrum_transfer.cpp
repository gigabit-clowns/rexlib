// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/spectrum_transfer.hpp>

#include <rexlib/em/ops/alignment/match_weighted_slices_likelihood_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"spectrum_transfer should name the table and the reader of its images, "
	"and read an input",
	"[spectrum_transfer]"
)
{
	STATIC_CHECK(
		std::is_same<
			spectrum_transfer::table_type<float>,
			spectrum_transfer_table
		>::value
	);
	STATIC_CHECK(
		std::is_same<
			spectrum_transfer::reader_type<float>,
			spectrum_transfer_reader<float>
		>::value
	);
	STATIC_CHECK( spectrum_transfer::has_input_type::value );
}

TEST_CASE(
	"spectrum_transfer should describe the images of a call",
	"[spectrum_transfer]"
)
{
	const auto parameters = spectrum_transfer::make_parameters(
		em::match_weighted_slices_likelihood_operation(
			em::gridding_window::linear()
		),
		6
	);
	const std::vector<float> weights(24, 1.0F);

	const auto table = spectrum_transfer::make_table(
		parameters,
		operand_core(2, {{ 6, 4, 1 }}, {{ 4, 1, 0 }}),
		joint_layout(),
		weights.data(),
		slice_disc(6, 2),
		slice_matching_tuning(0, 0, 0),
		loop_schedule()
	);

	CHECK( table.is_contiguous() );
	CHECK( table.get_core().get_extent(1) == 4 );
	CHECK( table.get_disc().get_last_shell() == 2 );
}
