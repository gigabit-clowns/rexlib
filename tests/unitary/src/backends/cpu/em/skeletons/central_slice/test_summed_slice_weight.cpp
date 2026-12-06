// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/summed_slice_weight.hpp>

#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>

#include <cstddef>
#include <vector>

using namespace rexlib::cpu;

namespace
{

/**
 * @brief A summed slice of extent 6 whose denominator image counts its
 * samples from 1.
 */
summed_slice<double> make_counted_sum()
{
	summed_slice<double> sum(6);
	for (std::size_t i = 0; i < 24; ++i)
	{
		sum.get_denominator()[i] = static_cast<double>(i + 1);
	}
	return sum;
}

} // anonymous namespace

TEST_CASE(
	"summed_slice_weight should read the weight of a stored element from "
	"the denominator image",
	"[summed_slice_weight]"
)
{
	const auto sum = make_counted_sum();

	const summed_slice_weight::slice_state<double> state(sum);

	CHECK( state.get_weight(0, 0) == 1.0 );
	CHECK( state.get_weight(0, 3) == 4.0 );
	CHECK( state.get_weight(2, 1) == 10.0 );
	CHECK( state.get_weight(5, 3) == 24.0 );
}

TEST_CASE(
	"summed_slice_weight should fill 1 for the numerator and the "
	"denominator image for the denominator",
	"[summed_slice_weight]"
)
{
	const auto sum = make_counted_sum();
	const summed_slice_weight::slice_state<double> state(sum);
	std::vector<double> numerator_weights(3, -1.0);
	std::vector<double> denominator_weights(3, -1.0);

	summed_slice_weight::fill(
		state,
		4,
		-2.0,
		1,
		3,
		numerator_weights.data(),
		denominator_weights.data()
	);

	CHECK( numerator_weights == std::vector<double>{ 1, 1, 1 } );
	CHECK( denominator_weights == std::vector<double>{ 18, 19, 20 } );
}

TEST_CASE(
	"summed_slice_weight should write nothing for an empty run",
	"[summed_slice_weight]"
)
{
	const auto sum = make_counted_sum();
	const summed_slice_weight::slice_state<double> state(sum);
	std::vector<double> numerator_weights(1, -1.0);
	std::vector<double> denominator_weights(1, -1.0);

	summed_slice_weight::fill(
		state,
		0,
		0.0,
		0,
		0,
		numerator_weights.data(),
		denominator_weights.data()
	);

	CHECK( numerator_weights == std::vector<double>{ -1 } );
	CHECK( denominator_weights == std::vector<double>{ -1 } );
}
