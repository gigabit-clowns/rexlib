// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_shell_tally.hpp>

#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <string>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"slice_shell_statistic should name the inputs of correlate_ctf_slices",
	"[slice_shell_statistic]"
)
{
	const em::correlate_ctf_slices_operation operation(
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

	CHECK( name_of(slice_shell_statistic::image_index) == "image" );
	CHECK( name_of(slice_shell_statistic::volume_index) == "volume" );
	CHECK( name_of(slice_shell_statistic::transform_index) == "transform" );
	CHECK( name_of(slice_shell_statistic::shift_index) == "shift" );
	CHECK( name_of(slice_shell_statistic::transfer_index) == "ctf" );
	CHECK( name_of(slice_shell_statistic::mark_index) == "weight" );
	CHECK( name_of(slice_shell_statistic::radial_index) == "radial_weight" );
}

TEST_CASE(
	"slice_shell_statistic should tally with slice_shell_tally",
	"[slice_shell_statistic]"
)
{
	STATIC_CHECK(
		std::is_same<
			slice_shell_statistic::tally_type<float>,
			slice_shell_tally<float>
		>::value
	);
}

TEMPLATE_TEST_CASE(
	"slice_shell_statistic should skip a hypothesis marked with 0",
	"[slice_shell_statistic]",
	float,
	double
)
{
	const auto mark = slice_shell_statistic::get_skipping_mark<TestType>();

	CHECK( mark == TestType(0) );
}
