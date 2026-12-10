// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/is_finite_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"is_finite_functor should tell finite real elements from the others",
	"[is_finite_functor]"
)
{
	const is_finite_functor is_finite;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK( is_finite(1.5F) );
	CHECK( is_finite(-0.0) );
	CHECK( is_finite(std::numeric_limits<double>::max()) );
	CHECK( is_finite(std::numeric_limits<float>::denorm_min()) );
	CHECK_FALSE( is_finite(infinity) );
	CHECK_FALSE( is_finite(-infinity) );
	CHECK_FALSE( is_finite(nan) );
	CHECK( std::is_same<decltype(is_finite(1.5F)), bool>::value );
}

TEST_CASE(
	"is_finite_functor should look at both parts of a complex element",
	"[is_finite_functor]"
)
{
	const is_finite_functor is_finite;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK( is_finite(standard(1.0F, -2.0F)) );
	CHECK_FALSE( is_finite(standard(infinity, 0.0F)) );
	CHECK_FALSE( is_finite(standard(0.0F, -infinity)) );
	CHECK_FALSE( is_finite(standard(nan, 0.0F)) );
	CHECK_FALSE( is_finite(standard(0.0F, nan)) );
	CHECK( is_finite(stand_in(1.0F, -2.0F)) );
	CHECK_FALSE( is_finite(stand_in(infinity, 0.0F)) );
	CHECK_FALSE( is_finite(stand_in(0.0F, -infinity)) );
	CHECK_FALSE( is_finite(stand_in(nan, 0.0F)) );
	CHECK_FALSE( is_finite(stand_in(0.0F, nan)) );
	CHECK_FALSE( is_finite(standard(nan, infinity)) );
}
