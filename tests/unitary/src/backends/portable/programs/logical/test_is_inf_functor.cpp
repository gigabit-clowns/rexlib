// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/is_inf_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"is_inf_functor should tell infinite real elements from the others",
	"[is_inf_functor]"
)
{
	const is_inf_functor is_inf;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK_FALSE( is_inf(1.5F) );
	CHECK_FALSE( is_inf(-0.0) );
	CHECK_FALSE( is_inf(std::numeric_limits<double>::max()) );
	CHECK_FALSE( is_inf(std::numeric_limits<float>::denorm_min()) );
	CHECK( is_inf(infinity) );
	CHECK( is_inf(-infinity) );
	CHECK_FALSE( is_inf(nan) );
	CHECK( std::is_same<decltype(is_inf(1.5F)), bool>::value );
}

TEST_CASE(
	"is_inf_functor should look at both parts of a complex element",
	"[is_inf_functor]"
)
{
	const is_inf_functor is_inf;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK_FALSE( is_inf(standard(1.0F, -2.0F)) );
	CHECK( is_inf(standard(infinity, 0.0F)) );
	CHECK( is_inf(standard(0.0F, -infinity)) );
	CHECK_FALSE( is_inf(standard(nan, 0.0F)) );
	CHECK_FALSE( is_inf(standard(0.0F, nan)) );
	CHECK_FALSE( is_inf(stand_in(1.0F, -2.0F)) );
	CHECK( is_inf(stand_in(infinity, 0.0F)) );
	CHECK( is_inf(stand_in(0.0F, -infinity)) );
	CHECK_FALSE( is_inf(stand_in(nan, 0.0F)) );
	CHECK_FALSE( is_inf(stand_in(0.0F, nan)) );
	CHECK( is_inf(standard(nan, infinity)) );
}
