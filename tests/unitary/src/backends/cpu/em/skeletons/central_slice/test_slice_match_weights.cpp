// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>

#include "fixtures/slice_matching_cases.hpp"

#include <cstddef>
#include <vector>

using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief Whether the weights cover the samples a match reads and hold
 * m r at each of them.
 */
bool holds_reference(
	const slice_match_weights<double> &weights,
	std::size_t n,
	const std::vector<double> &radial
)
{
	const auto h = n / 2 + 1;
	for (std::size_t row = 0; row < n; ++row)
	{
		const auto covered = static_cast<std::size_t>(
			weights.get_disc().get_column_count(row)
		);
		for (std::size_t column = 0; column < h; ++column)
		{
			if ((column < covered) != is_matched(n, radial, row, column))
			{
				return false;
			}
			if (
				column < covered &&
				weights.get_row(row)[column] !=
					reference_match_weight(n, radial, row, column)
			)
			{
				return false;
			}
		}
	}
	return true;
}

} // anonymous namespace

TEST_CASE(
	"slice_match_weights should start with an empty disc",
	"[slice_match_weights]"
)
{
	const slice_match_weights<double> weights(8);

	CHECK( weights.get_disc().get_extent() == 8 );
	CHECK( weights.get_disc().get_last_shell() == -1 );
	for (std::size_t row = 0; row < 8; ++row)
	{
		CHECK( weights.get_disc().get_column_count(row) == 0 );
	}
}

TEST_CASE(
	"slice_match_weights should weigh a sample by the radial weight of its "
	"shell, once in the first column and twice elsewhere",
	"[slice_match_weights]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8, 12);
	std::vector<double> radial(n / 2 + 1);
	for (std::size_t shell = 0; shell < radial.size(); ++shell)
	{
		radial[shell] = 0.5 + 0.25 * static_cast<double>(shell);
	}

	slice_match_weights<double> weights(n);
	weights.set_radial_weights(radial.data(), 1);

	CHECK( holds_reference(weights, n, radial) );
}

TEST_CASE(
	"slice_match_weights should cover the disc of the last shell whose "
	"weight is not 0, and keep a weight of 0 before it",
	"[slice_match_weights]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 9, 10);
	std::vector<double> radial(n / 2 + 1, 0.0);
	radial[0] = 1.5;
	radial[2] = 0.75;
	radial[3] = 2.0;

	slice_match_weights<double> weights(n);
	weights.set_radial_weights(radial.data(), 1);

	CHECK( weights.get_disc().get_last_shell() == 3 );
	CHECK( weights.get_row(1)[0] == 0.0 );
	CHECK( holds_reference(weights, n, radial) );
}

TEST_CASE(
	"slice_match_weights should read radial weights that are not contiguous",
	"[slice_match_weights]"
)
{
	const std::size_t n = 8;
	const std::vector<double> radial = { 1.0, 0.5, 2.0, 0.25, 4.0 };
	std::vector<double> spaced(3 * radial.size(), -7.0);
	std::vector<double> reversed(radial.size());
	for (std::size_t shell = 0; shell < radial.size(); ++shell)
	{
		spaced[3 * shell] = radial[shell];
		reversed[radial.size() - 1 - shell] = radial[shell];
	}

	slice_match_weights<double> weights(n);

	weights.set_radial_weights(spaced.data(), 3);
	CHECK( holds_reference(weights, n, radial) );

	weights.set_radial_weights(&reversed.back(), -1);
	CHECK( holds_reference(weights, n, radial) );
}

TEST_CASE(
	"slice_match_weights should replace its weights and its disc",
	"[slice_match_weights]"
)
{
	const std::size_t n = 9;
	const std::vector<double> wide = { 1.0, 0.5, 2.0, 0.25, 4.0 };
	const std::vector<double> narrow = { 3.0, 0.125, 0.0, 0.0, 0.0 };
	const std::vector<double> none(5, 0.0);

	slice_match_weights<double> weights(n);
	weights.set_radial_weights(wide.data(), 1);

	weights.set_radial_weights(narrow.data(), 1);
	CHECK( weights.get_disc().get_last_shell() == 1 );
	CHECK( holds_reference(weights, n, narrow) );

	weights.set_radial_weights(none.data(), 1);
	CHECK( weights.get_disc().get_last_shell() == -1 );
	CHECK( holds_reference(weights, n, none) );
}
