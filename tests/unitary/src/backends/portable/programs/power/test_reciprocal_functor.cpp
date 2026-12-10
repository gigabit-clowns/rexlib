// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/power/reciprocal_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"reciprocal_functor should divide one by a floating point element",
	"[reciprocal_functor]"
)
{
	const reciprocal_functor reciprocal;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( reciprocal(4.0) == 0.25 );
	CHECK( reciprocal(-0.5F) == -2.0F );
	CHECK( reciprocal(0.0) == infinity );
	CHECK( reciprocal(-0.0) == -infinity );
	CHECK( reciprocal(infinity) == 0.0 );
	CHECK( std::isnan(reciprocal(nan)) );
	CHECK( std::is_same<decltype(reciprocal(1.0F)), float>::value );
}

TEST_CASE(
	"reciprocal_functor should divide one by a complex element",
	"[reciprocal_functor]"
)
{
	const reciprocal_functor reciprocal;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// 1 / 2i = -i / 2
	CHECK( reciprocal(standard(0.0F, 2.0F)) == standard(0.0F, -0.5F) );
	CHECK( reciprocal(stand_in(0.0, 2.0)) == stand_in(0.0, -0.5) );
}
