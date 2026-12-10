// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/selection/where_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"where_functor should choose the first element for a true condition and "
	"the second for a false one",
	"[where_functor]"
)
{
	const where_functor where;

	CHECK( where(true, 1, 2) == 1 );
	CHECK( where(false, 1, 2) == 2 );
	CHECK( where(true, std::uint8_t(200), std::uint8_t(7)) == 200 );
	CHECK( where(false, -1.5F, 2.5F) == 2.5F );
	CHECK_FALSE( where(false, true, false) );
	CHECK(
		std::is_same<
			decltype(where(true, std::int8_t(1), std::int8_t(2))),
			std::int8_t
		>::value
	);
}

TEST_CASE(
	"where_functor should return the element chosen unchanged, whatever the "
	"other is",
	"[where_functor]"
)
{
	const where_functor where;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( where(true, 1.0, nan) == 1.0 );
	CHECK( std::isnan(where(false, 1.0, nan)) );
	CHECK( std::signbit(where(true, -0.0, 0.0)) );
}

TEST_CASE(
	"where_functor should choose between two complex elements",
	"[where_functor]"
)
{
	const where_functor where;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK(
		where(true, standard(1.0F, 2.0F), standard(3.0F, 4.0F)) ==
		standard(1.0F, 2.0F)
	);
	CHECK(
		where(false, stand_in(1.0, 2.0), stand_in(3.0, 4.0)) ==
		stand_in(3.0, 4.0)
	);
}
