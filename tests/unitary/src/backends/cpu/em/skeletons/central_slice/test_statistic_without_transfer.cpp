// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/statistic_without_transfer.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <rexlib/em/ops/alignment/correlate_slices_operation.hpp>
#include <rexlib/em/ops/alignment/match_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <string>
#include <type_traits>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"statistic_without_transfer should name the inputs of "
	"match_slices_likelihood",
	"[statistic_without_transfer]"
)
{
	using statistic_type =
		statistic_without_transfer<slice_likelihood_statistic>;
	const em::match_slices_likelihood_operation operation(
		em::gridding_window::linear()
	);
	const auto input_names =
		operation.get_descriptor().get_input_operand_names();
	const auto name_of = [&] (std::size_t input)
	{
		return std::string(input_names[input]);
	};

	CHECK( name_of(statistic_type::mark_index) == "log_prior" );
	CHECK( name_of(statistic_type::image_index) == "image" );
	CHECK( name_of(statistic_type::volume_index) == "volume" );
	CHECK( name_of(statistic_type::transform_index) == "transform" );
	CHECK( name_of(statistic_type::shift_index) == "shift" );
	CHECK( name_of(statistic_type::radial_index) == "radial_weight" );
}

TEST_CASE(
	"statistic_without_transfer should name the inputs of correlate_slices",
	"[statistic_without_transfer]"
)
{
	using statistic_type = statistic_without_transfer<slice_shell_statistic>;
	const em::correlate_slices_operation operation(
		em::gridding_window::linear()
	);
	const auto input_names =
		operation.get_descriptor().get_input_operand_names();
	const auto name_of = [&] (std::size_t input)
	{
		return std::string(input_names[input]);
	};

	CHECK( name_of(statistic_type::image_index) == "image" );
	CHECK( name_of(statistic_type::volume_index) == "volume" );
	CHECK( name_of(statistic_type::transform_index) == "transform" );
	CHECK( name_of(statistic_type::shift_index) == "shift" );
	CHECK( name_of(statistic_type::mark_index) == "weight" );
	CHECK( name_of(statistic_type::radial_index) == "radial_weight" );
}

TEST_CASE(
	"statistic_without_transfer should tally and skip as the statistic it is "
	"made from",
	"[statistic_without_transfer]"
)
{
	using likelihood_type =
		statistic_without_transfer<slice_likelihood_statistic>;
	using shell_type = statistic_without_transfer<slice_shell_statistic>;

	STATIC_CHECK(
		std::is_same<
			likelihood_type::tally_type<float>,
			slice_likelihood_statistic::tally_type<float>
		>::value
	);
	STATIC_CHECK(
		std::is_same<
			shell_type::tally_type<double>,
			slice_shell_statistic::tally_type<double>
		>::value
	);
	CHECK(
		likelihood_type::get_skipping_mark<float>() ==
		slice_likelihood_statistic::get_skipping_mark<float>()
	);
	CHECK( shell_type::get_skipping_mark<double>() == 0.0 );
}
