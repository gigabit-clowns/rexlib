// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/complex/conjugate_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"conjugate_functor should return a real element as it is",
	"[conjugate_functor]"
)
{
	const conjugate_functor conjugate;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( conjugate(std::int8_t(-5)) == -5 );
	CHECK(
		conjugate(std::numeric_limits<std::uint64_t>::max()) ==
		std::numeric_limits<std::uint64_t>::max()
	);
	CHECK( conjugate(-2.5F) == -2.5F );
	CHECK( std::signbit(conjugate(-0.0)) );
	CHECK( std::isnan(conjugate(nan)) );
	CHECK(
		std::is_same<decltype(conjugate(std::int8_t(1))), std::int8_t>::value
	);
	CHECK( std::is_same<decltype(conjugate(1.0F)), float>::value );
}

TEST_CASE(
	"conjugate_functor should change the sign of the imaginary part of a "
	"complex element",
	"[conjugate_functor]"
)
{
	const conjugate_functor conjugate;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK( conjugate(standard(1.0F, 2.0F)) == standard(1.0F, -2.0F) );
	CHECK( conjugate(standard(-3.0F, -4.0F)) == standard(-3.0F, 4.0F) );
	CHECK( conjugate(stand_in(1.0, 2.0)) == stand_in(1.0, -2.0) );
	CHECK( std::signbit(conjugate(stand_in(1.0, 0.0)).imag()) );
	CHECK(
		std::is_same<decltype(conjugate(stand_in(1.0, 2.0))), stand_in>::value
	);
}
