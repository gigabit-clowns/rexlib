// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/programs/power/softmax_map_functor.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;
using Catch::Matchers::WithinULP;

TEST_CASE(
	"softmax_map_functor should divide the exponential relative to the "
	"largest element by the divisor",
	"[softmax_map_functor]"
)
{
	const softmax_map_functor softmax;
	const softmax_statistics<double> doubles{ 3.0, 2.0 };
	const auto lowest = -std::numeric_limits<double>::infinity();

	CHECK( softmax(3.0, doubles) == 0.5 );
	CHECK_THAT( softmax(2.0, doubles), WithinULP(std::exp(-1.0) / 2.0, 1) );
	CHECK( softmax(lowest, doubles) == 0.0 );

	const softmax_statistics<float> singles{ 3.0F, 2.0F };
	CHECK( softmax(3.0F, singles) == 0.5F );
	CHECK_THAT(
		softmax(0.5F, singles),
		WithinULP(std::exp(-2.5F) / 2.0F, 1)
	);
	CHECK( std::is_same<decltype(softmax(1.0F, singles)), float>::value );
}

TEST_CASE(
	"softmax_map_functor should give not-a-numbers for a divisor that is "
	"not a number",
	"[softmax_map_functor]"
)
{
	const softmax_map_functor softmax;
	const softmax_statistics<float> statistics{
		std::numeric_limits<float>::infinity(),
		std::numeric_limits<float>::quiet_NaN()
	};

	CHECK( std::isnan(softmax(1.0F, statistics)) );
	CHECK(
		std::isnan(softmax(std::numeric_limits<float>::infinity(), statistics))
	);
}
