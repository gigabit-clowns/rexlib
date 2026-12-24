// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/numerical/arithmetic.hpp>

#include "../fixtures/stand_in_complex.hpp"

#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"sum_of, difference_of and product_of should compute with elements",
	"[arithmetic]"
)
{
	CHECK( sum_of(2, 5) == 7 );
	CHECK( difference_of(2, 5) == -3 );
	CHECK( product_of(2, 5) == 10 );
	CHECK( sum_of(1.5, 0.25) == 1.75 );
	CHECK( difference_of(1.5, 0.25) == 1.25 );
	CHECK( product_of(1.5, 0.25) == 0.375 );
}

TEST_CASE(
	"sum_of, difference_of and product_of should wrap to the element type",
	"[arithmetic]"
)
{
	const std::uint8_t large = 200;
	const std::uint8_t small = 100;

	CHECK( sum_of(large, small) == std::uint8_t(44) );
	CHECK( difference_of(small, large) == std::uint8_t(156) );
	CHECK( product_of(large, small) == std::uint8_t(32) );
}

TEST_CASE(
	"sum_of, difference_of and product_of should wrap a signed integer at "
	"the bounds of its type",
	"[arithmetic]"
)
{
	const auto lowest32 = std::numeric_limits<std::int32_t>::lowest();
	const auto highest32 = std::numeric_limits<std::int32_t>::max();
	const auto lowest64 = std::numeric_limits<std::int64_t>::lowest();
	const auto highest64 = std::numeric_limits<std::int64_t>::max();

	CHECK( sum_of(highest32, std::int32_t(1)) == lowest32 );
	CHECK( difference_of(lowest32, std::int32_t(1)) == highest32 );
	CHECK( product_of(highest32, std::int32_t(2)) == std::int32_t(-2) );
	CHECK( product_of(lowest32, std::int32_t(-1)) == lowest32 );
	CHECK( sum_of(highest64, std::int64_t(1)) == lowest64 );
	CHECK( difference_of(lowest64, std::int64_t(1)) == highest64 );
	CHECK( product_of(highest64, std::int64_t(2)) == std::int64_t(-2) );
	CHECK( product_of(lowest64, std::int64_t(-1)) == lowest64 );
}

TEST_CASE(
	"product_of should wrap unsigned integers that promote to a signed "
	"one",
	"[arithmetic]"
)
{
	const std::uint16_t highest = 65535;

	CHECK( product_of(highest, highest) == std::uint16_t(1) );
}

TEST_CASE(
	"to_wrapping should convert an integer to the unsigned type of its "
	"promotion",
	"[arithmetic]"
)
{
	using unsigned64 = std::uint64_t;

	CHECK(
		std::is_same<decltype(to_wrapping(std::int8_t(1))), unsigned>::value
	);
	CHECK(
		std::is_same<decltype(to_wrapping(std::uint16_t(1))), unsigned>::value
	);
	CHECK(
		std::is_same<decltype(to_wrapping(std::int64_t(1))), unsigned64>::value
	);
	CHECK(
		std::is_same<decltype(to_wrapping(unsigned64(1))), unsigned64>::value
	);
	CHECK(
		to_wrapping(std::int8_t(-1)) == std::numeric_limits<unsigned>::max()
	);
	CHECK(
		to_wrapping(std::int64_t(-1))
			== std::numeric_limits<unsigned64>::max()
	);
	CHECK( to_wrapping(std::uint16_t(65535)) == 65535U );
}

TEST_CASE(
	"to_wrapping should return an element that is not an integer as it is",
	"[arithmetic]"
)
{
	const std::complex<double> z(1.0, -2.0);

	CHECK( std::is_same<decltype(to_wrapping(1.5F)), float>::value );
	CHECK( to_wrapping(1.5F) == 1.5F );
	CHECK( to_wrapping(z) == z );
}

TEST_CASE(
	"sum_of should be the disjunction of two booleans",
	"[arithmetic]"
)
{
	CHECK_FALSE( sum_of(false, false) );
	CHECK( sum_of(true, false) );
	CHECK( sum_of(false, true) );
	CHECK( sum_of(true, true) );
}

TEST_CASE(
	"difference_of should be the exclusive disjunction of two booleans",
	"[arithmetic]"
)
{
	CHECK_FALSE( difference_of(false, false) );
	CHECK( difference_of(true, false) );
	CHECK( difference_of(false, true) );
	CHECK_FALSE( difference_of(true, true) );
}

TEST_CASE(
	"product_of should be the conjunction of two booleans",
	"[arithmetic]"
)
{
	CHECK_FALSE( product_of(false, false) );
	CHECK_FALSE( product_of(true, false) );
	CHECK_FALSE( product_of(false, true) );
	CHECK( product_of(true, true) );
}

TEST_CASE(
	"conjugated_product_of should be the plain product of real elements",
	"[arithmetic]"
)
{
	CHECK( conjugated_product_of(3, -4) == -12 );
	CHECK( conjugated_product_of(1.5F, 2.0F) == 3.0F );
}

TEST_CASE(
	"conjugated_product_of should conjugate its first complex element",
	"[arithmetic]"
)
{
	const std::complex<double> x(1.0, 2.0);
	const std::complex<double> y(3.0, -1.0);

	// (1 - 2i)(3 - i) = 1 - 7i
	CHECK( conjugated_product_of(x, y) == std::complex<double>(1.0, -7.0) );
	CHECK( conjugated_product_of(x, x) == std::complex<double>(5.0, 0.0) );
}

TEST_CASE(
	"conjugated_product_of should conjugate a complex element of another "
	"library",
	"[arithmetic]"
)
{
	using complex = rexlib::test::stand_in_complex<double>;
	const complex x(1.0, 2.0);
	const complex y(3.0, -1.0);

	// (1 - 2i)(3 - i) = 1 - 7i
	CHECK( conjugated_product_of(x, y) == complex(1.0, -7.0) );
}

TEST_CASE(
	"product_of should multiply each part of a complex element by a real one",
	"[arithmetic]"
)
{
	using standard = std::complex<double>;
	using stand_in = rexlib::test::stand_in_complex<float>;
	const auto infinity = std::numeric_limits<double>::infinity();

	CHECK( product_of(standard(1.5, -2.0), 4.0) == standard(6.0, -8.0) );
	CHECK( product_of(stand_in(1.5F, -2.0F), 4.0F) == stand_in(6.0F, -8.0F) );
	CHECK( product_of(standard(infinity, 1.0), 2.0) == standard(infinity, 2.0) );
}
