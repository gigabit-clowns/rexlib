// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_tally.hpp>

#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <limits>
#include <string>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"slice_likelihood_statistic should name the inputs of "
	"match_ctf_slices_likelihood",
	"[slice_likelihood_statistic]"
)
{
	const em::match_ctf_slices_likelihood_operation operation(
		em::gridding_window::linear(),
		em::ctf_optics(300, 2.7, 0.1),
		1.5
	);
	const auto input_names =
		operation.get_descriptor().get_input_operand_names();
	const auto name_of = [&] (std::size_t input)
	{
		return std::string(input_names[input]);
	};

	CHECK( name_of(slice_likelihood_statistic::mark_index) == "log_prior" );
	CHECK( name_of(slice_likelihood_statistic::image_index) == "image" );
	CHECK( name_of(slice_likelihood_statistic::volume_index) == "volume" );
	CHECK(
		name_of(slice_likelihood_statistic::transform_index) == "transform"
	);
	CHECK( name_of(slice_likelihood_statistic::shift_index) == "shift" );
	CHECK( name_of(slice_likelihood_statistic::transfer_index) == "ctf" );
	CHECK(
		name_of(slice_likelihood_statistic::radial_index) == "radial_weight"
	);
}

TEST_CASE(
	"slice_likelihood_statistic should tally with slice_likelihood_tally",
	"[slice_likelihood_statistic]"
)
{
	STATIC_CHECK(
		std::is_same<
			slice_likelihood_statistic::tally_type<float>,
			slice_likelihood_tally<float>
		>::value
	);
}

TEMPLATE_TEST_CASE(
	"slice_likelihood_statistic should skip a hypothesis marked with minus "
	"infinity",
	"[slice_likelihood_statistic]",
	float,
	double
)
{
	const auto mark = slice_likelihood_statistic::get_skipping_mark<TestType>();

	CHECK( mark == -std::numeric_limits<TestType>::infinity() );
}
