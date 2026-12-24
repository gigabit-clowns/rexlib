// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/multiply_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"multiply_functor should multiply two elements",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;

	CHECK( multiply(2, 5) == 10 );
	CHECK( multiply(std::int64_t(-9), std::int64_t(4)) == -36 );
	CHECK( multiply(1.5F, 0.25F) == 0.375F );
	CHECK( multiply(1.5, -4.0) == -6.0 );
}

TEST_CASE(
	"multiply_functor should wrap the product to the type of the elements",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;

	CHECK(
		multiply(std::uint8_t(200), std::uint8_t(100)) == std::uint8_t(32)
	);
	CHECK(
		multiply(std::int8_t(64), std::int8_t(2)) == std::int8_t(-128)
	);
	CHECK(
		multiply(std::numeric_limits<std::int32_t>::max(), std::int32_t(2))
			== std::int32_t(-2)
	);
	CHECK(
		multiply(std::uint16_t(65535), std::uint16_t(65535))
			== std::uint16_t(1)
	);
}

TEST_CASE(
	"multiply_functor should be the conjunction of two booleans",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;

	CHECK_FALSE( multiply(false, false) );
	CHECK_FALSE( multiply(true, false) );
	CHECK( multiply(true, true) );
}

TEST_CASE(
	"multiply_functor should multiply two complex elements",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	// (1 + 2i)(3 - i) = 5 + 5i
	CHECK(
		multiply(standard(1.0F, 2.0F), standard(3.0F, -1.0F)) ==
		standard(5.0F, 5.0F)
	);
	CHECK(
		multiply(stand_in(1.0, 2.0), stand_in(3.0, -1.0)) ==
		stand_in(5.0, 5.0)
	);
}

TEST_CASE(
	"multiply_functor should multiply each part of a complex element by a "
	"real one, in either order",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK( multiply(standard(1.0F, -2.0F), 3.0F) == standard(3.0F, -6.0F) );
	CHECK( multiply(3.0F, standard(1.0F, -2.0F)) == standard(3.0F, -6.0F) );
	CHECK( multiply(stand_in(1.0, -2.0), 0.5) == stand_in(0.5, -1.0) );
	CHECK( multiply(0.5, stand_in(1.0, -2.0)) == stand_in(0.5, -1.0) );
}

TEST_CASE(
	"multiply_functor should keep a finite part finite beside an infinite one",
	"[multiply_functor]"
)
{
	const multiply_functor multiply;
	using standard = std::complex<float>;
	const auto infinity = std::numeric_limits<float>::infinity();

	CHECK(
		multiply(standard(infinity, 1.0F), 2.0F) == standard(infinity, 2.0F)
	);
	CHECK(
		multiply(2.0F, standard(1.0F, infinity)) == standard(2.0F, infinity)
	);
}
