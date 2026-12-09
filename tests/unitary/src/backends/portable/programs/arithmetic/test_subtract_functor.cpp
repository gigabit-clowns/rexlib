// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/subtract_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"subtract_functor should subtract an element from another",
	"[subtract_functor]"
)
{
	const subtract_functor subtract;

	CHECK( subtract(2, 5) == -3 );
	CHECK( subtract(std::int64_t(-9), std::int64_t(4)) == -13 );
	CHECK( subtract(1.5F, 0.25F) == 1.25F );
	CHECK( subtract(1.5, 0.25) == 1.25 );
}

TEST_CASE(
	"subtract_functor should wrap the difference to the type of the "
	"elements",
	"[subtract_functor]"
)
{
	const subtract_functor subtract;

	CHECK(
		subtract(std::uint8_t(100), std::uint8_t(200)) == std::uint8_t(156)
	);
	CHECK(
		subtract(std::int8_t(-128), std::int8_t(1)) == std::int8_t(127)
	);
	CHECK(
		subtract(std::numeric_limits<std::int32_t>::lowest(), std::int32_t(1))
			== std::numeric_limits<std::int32_t>::max()
	);
}

TEST_CASE(
	"subtract_functor should be the exclusive disjunction of two booleans",
	"[subtract_functor]"
)
{
	const subtract_functor subtract;

	CHECK_FALSE( subtract(false, false) );
	CHECK( subtract(true, false) );
	CHECK( subtract(false, true) );
	CHECK_FALSE( subtract(true, true) );
}

TEST_CASE(
	"subtract_functor should subtract two complex elements",
	"[subtract_functor]"
)
{
	const subtract_functor subtract;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK(
		subtract(standard(1.0F, 2.0F), standard(3.0F, -1.0F)) ==
		standard(-2.0F, 3.0F)
	);
	CHECK(
		subtract(stand_in(1.0, 2.0), stand_in(3.0, -1.0)) ==
		stand_in(-2.0, 3.0)
	);
}
