// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>

#include "../../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"add_functor should add two elements",
	"[add_functor]"
)
{
	const add_functor add;

	CHECK( add(2, 5) == 7 );
	CHECK( add(std::int64_t(-9), std::int64_t(4)) == -5 );
	CHECK( add(1.5F, 0.25F) == 1.75F );
	CHECK( add(1.5, 0.25) == 1.75 );
}

TEST_CASE(
	"add_functor should wrap the sum to the type of the elements",
	"[add_functor]"
)
{
	const add_functor add;

	CHECK( add(std::uint8_t(200), std::uint8_t(100)) == std::uint8_t(44) );
	CHECK( add(std::int8_t(127), std::int8_t(1)) == std::int8_t(-128) );
	CHECK(
		add(std::numeric_limits<std::int32_t>::max(), std::int32_t(1))
			== std::numeric_limits<std::int32_t>::lowest()
	);
}

TEST_CASE(
	"add_functor should be the disjunction of two booleans",
	"[add_functor]"
)
{
	const add_functor add;

	CHECK_FALSE( add(false, false) );
	CHECK( add(true, false) );
	CHECK( add(true, true) );
}

TEST_CASE(
	"add_functor should add two complex elements",
	"[add_functor]"
)
{
	const add_functor add;
	using standard = std::complex<float>;
	using stand_in = rexlib::test::stand_in_complex<double>;

	CHECK(
		add(standard(1.0F, 2.0F), standard(3.0F, -1.0F)) ==
		standard(4.0F, 1.0F)
	);
	CHECK(
		add(stand_in(1.0, 2.0), stand_in(3.0, -1.0)) == stand_in(4.0, 1.0)
	);
}
