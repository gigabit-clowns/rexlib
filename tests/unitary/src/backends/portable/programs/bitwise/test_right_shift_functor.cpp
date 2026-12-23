// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/bitwise/right_shift_functor.hpp>

#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"right_shift_functor should move the bits of an integer towards the least "
	"significant one",
	"[right_shift_functor]"
)
{
	const right_shift_functor right_shift;

	CHECK( right_shift(std::uint8_t(0x80), std::uint8_t(7)) == 1 );
	CHECK( right_shift(std::int32_t(5), std::int32_t(0)) == 5 );
	CHECK( right_shift(std::int32_t(48), std::int32_t(4)) == 3 );
	CHECK( right_shift(std::int64_t(7), std::int64_t(63)) == 0 );
}

TEST_CASE(
	"right_shift_functor should fill an unsigned integer with zeros",
	"[right_shift_functor]"
)
{
	const right_shift_functor right_shift;

	CHECK( right_shift(std::uint8_t(0xFF), std::uint8_t(4)) == 0x0F );
	CHECK( right_shift(std::uint32_t(0x80000000), std::uint32_t(31)) == 1U );
	CHECK( right_shift(~std::uint64_t(0), std::uint64_t(63)) == 1U );
}

TEST_CASE(
	"right_shift_functor should fill a signed integer with copies of its sign "
	"bit",
	"[right_shift_functor]"
)
{
	const right_shift_functor right_shift;

	CHECK( right_shift(std::int8_t(-128), std::int8_t(7)) == -1 );
	CHECK( right_shift(std::int32_t(-8), std::int32_t(1)) == -4 );
	CHECK(
		right_shift(
			std::numeric_limits<std::int64_t>::lowest(),
			std::int64_t(63)
		)
			== -1
	);
}

TEMPLATE_TEST_CASE(
	"right_shift_functor should shift every bit out for a count not less "
	"than the bits of the type",
	"[right_shift_functor]",
	std::int8_t,
	std::uint8_t,
	std::int16_t,
	std::uint16_t,
	std::int32_t,
	std::uint32_t,
	std::int64_t,
	std::uint64_t
)
{
	const right_shift_functor right_shift;
	using limits = std::numeric_limits<TestType>;
	const auto bits = static_cast<TestType>(8 * sizeof(TestType));

	CHECK( right_shift(limits::max(), bits) == TestType(0) );
	CHECK( right_shift(limits::max(), limits::max()) == TestType(0) );
}

TEMPLATE_TEST_CASE(
	"right_shift_functor should shift every bit of a signed integer out for "
	"a negative count",
	"[right_shift_functor]",
	std::int8_t,
	std::int16_t,
	std::int32_t,
	std::int64_t
)
{
	const right_shift_functor right_shift;
	using limits = std::numeric_limits<TestType>;
	const auto bits = static_cast<TestType>(8 * sizeof(TestType));

	CHECK( right_shift(TestType(5), TestType(-1)) == TestType(0) );
	CHECK( right_shift(TestType(5), limits::lowest()) == TestType(0) );
	CHECK( right_shift(TestType(-5), TestType(-1)) == TestType(-1) );
	CHECK( right_shift(TestType(-5), bits) == TestType(-1) );
}
