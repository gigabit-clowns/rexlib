// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/logical/is_nan_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"is_nan_functor should tell a real NaN from the other elements",
	"[is_nan_functor]"
)
{
	const is_nan_functor is_nan;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK_FALSE( is_nan(1.5F) );
	CHECK_FALSE( is_nan(-0.0) );
	CHECK_FALSE( is_nan(std::numeric_limits<double>::max()) );
	CHECK_FALSE( is_nan(std::numeric_limits<float>::denorm_min()) );
	CHECK_FALSE( is_nan(infinity) );
	CHECK_FALSE( is_nan(-infinity) );
	CHECK( is_nan(nan) );
	CHECK( std::is_same<decltype(is_nan(1.5F)), bool>::value );
}

TEST_CASE(
	"is_nan_functor should look at both parts of a complex element",
	"[is_nan_functor]"
)
{
	const is_nan_functor is_nan;
	const auto nan = std::numeric_limits<float>::quiet_NaN();
	const auto infinity = std::numeric_limits<float>::infinity();
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<float>;

	CHECK_FALSE( is_nan(standard(1.0F, -2.0F)) );
	CHECK_FALSE( is_nan(standard(infinity, 0.0F)) );
	CHECK_FALSE( is_nan(standard(0.0F, -infinity)) );
	CHECK( is_nan(standard(nan, 0.0F)) );
	CHECK( is_nan(standard(0.0F, nan)) );
	CHECK_FALSE( is_nan(stand_in(1.0F, -2.0F)) );
	CHECK_FALSE( is_nan(stand_in(infinity, 0.0F)) );
	CHECK_FALSE( is_nan(stand_in(0.0F, -infinity)) );
	CHECK( is_nan(stand_in(nan, 0.0F)) );
	CHECK( is_nan(stand_in(0.0F, nan)) );
	CHECK( is_nan(standard(nan, infinity)) );
}
