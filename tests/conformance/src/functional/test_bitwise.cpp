// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/bitwise.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_not_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_or_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_xor_operation.hpp>
#include <rexlib/ops/bitwise/left_shift_operation.hpp>
#include <rexlib/ops/bitwise/right_shift_operation.hpp>

#include <cstdint>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::elementwise_verb_fixture;

namespace
{

// An element as a signed integer wide enough for every shift here, which
// keeps a boolean from reaching a shift operator.
template <typename T>
std::int64_t widened(T x)
{
	return static_cast<std::int64_t>(x);
}

} // anonymous namespace

// The combining operations admit booleans and characters as well as the
// integers, and a boolean holds only the bits zero and one. Cases over the
// whole domain therefore use operands of zero and one, where every type
// agrees; the multi-bit cases are restricted to the integers, which are
// the types that have more than one bit of value to combine.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_and keeps the bits set in both elements",
	"[array_bitwise]"
)
{
	check_binary<bitwise_and_operation>(
		rexlib::bitwise_and,
		{ 1, 0 },
		{ 0, 1, 1 },
		[](auto x, auto y) { return x & y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_and combines the bits of two integers",
	"[array_bitwise]"
)
{
	// 0b1100 & 0b1010 == 0b1000
	check_binary<bitwise_and_operation, integral_type_domain>(
		rexlib::bitwise_and,
		{ 12, 7, 5 },
		{ 10, 3 },
		[](auto x, auto y) { return x & y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_or keeps the bits set in either element",
	"[array_bitwise]"
)
{
	check_binary<bitwise_or_operation>(
		rexlib::bitwise_or,
		{ 1, 0 },
		{ 0, 1, 0 },
		[](auto x, auto y) { return x | y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_or combines the bits of two integers",
	"[array_bitwise]"
)
{
	// 0b1100 | 0b1010 == 0b1110
	check_binary<bitwise_or_operation, integral_type_domain>(
		rexlib::bitwise_or,
		{ 12, 7, 5 },
		{ 10, 3 },
		[](auto x, auto y) { return x | y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_xor keeps the bits set in exactly one element",
	"[array_bitwise]"
)
{
	check_binary<bitwise_xor_operation>(
		rexlib::bitwise_xor,
		{ 1, 0 },
		{ 1, 0, 0 },
		[](auto x, auto y) { return x ^ y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_xor combines the bits of two integers",
	"[array_bitwise]"
)
{
	// 0b1100 ^ 0b1010 == 0b0110
	check_binary<bitwise_xor_operation, integral_type_domain>(
		rexlib::bitwise_xor,
		{ 12, 7, 5 },
		{ 10, 3 },
		[](auto x, auto y) { return x ^ y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_not complements the bits of a signed integer",
	"[array_bitwise]"
)
{
	// Complementing a two's complement integer negates it and subtracts
	// one. Restricted to the signed types, the result for an unsigned one
	// depending on its width.
	check_unary<bitwise_not_operation, signed_integer_type_domain>(
		rexlib::bitwise_not,
		{ 12, -5, 0 },
		[](auto x) { return ~x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"bitwise_not negates a boolean rather than complementing its storage",
	"[array_bitwise]"
)
{
	// Complementing the byte a boolean occupies would give -2, which
	// converts back to true and would leave the operation doing nothing.
	check_unary<bitwise_not_operation, boolean_type_domain>(
		rexlib::bitwise_not,
		{ 1, 0 },
		[](auto x) { return !x; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"left_shift moves the bits of each element up",
	"[array_bitwise]"
)
{
	// 0b0011 << 2 == 0b1100
	check_binary<left_shift_operation>(
		rexlib::left_shift,
		{ 3, 1, 0 },
		{ 2, 1 },
		[](auto x, auto y) { return widened(x) << widened(y); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"right_shift moves the bits of each element down",
	"[array_bitwise]"
)
{
	// 0b1100 >> 2 == 0b0011
	check_binary<right_shift_operation>(
		rexlib::right_shift,
		{ 12, 7, 1 },
		{ 2, 1 },
		[](auto x, auto y) { return widened(x) >> widened(y); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"right_shift of a negative element keeps its sign",
	"[array_bitwise]"
)
{
	// An arithmetic shift, which C++20 requires and every earlier
	// implementation performed anyway.
	check_binary<right_shift_operation, signed_integer_type_domain>(
		rexlib::right_shift,
		{ -12, -7, -1 },
		{ 2, 1 },
		[](auto x, auto y) { return widened(x) >> widened(y); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"left_shift by the bits of the type or more is zero",
	"[array_bitwise]"
)
{
	check_binary<left_shift_operation>(
		rexlib::left_shift,
		{ 3, 1, 127 },
		{ 64, 100 },
		[](auto, auto) { return 0; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"right_shift by the bits of the type or more is zero",
	"[array_bitwise]"
)
{
	check_binary<right_shift_operation>(
		rexlib::right_shift,
		{ 3, 1, 127 },
		{ 64, 100 },
		[](auto, auto) { return 0; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"left_shift by a negative count is zero",
	"[array_bitwise]"
)
{
	check_binary<left_shift_operation, signed_integer_type_domain>(
		rexlib::left_shift,
		{ 3, -1, 127 },
		{ -1, -100 },
		[](auto, auto) { return 0; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"right_shift of every bit leaves the sign of a signed element",
	"[array_bitwise]"
)
{
	check_binary<right_shift_operation, signed_integer_type_domain>(
		rexlib::right_shift,
		{ 3, -1, -127 },
		{ -1, 64 },
		[](auto x, auto) { return x < 0 ? -1 : 0; }
	);
}
