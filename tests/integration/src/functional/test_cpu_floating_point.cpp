// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/floating_point.hpp>

#include "fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/floating_point/copysign_operation.hpp>
#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::elementwise_verb_fixture;

// These report on the sign a representation carries rather than on a
// magnitude, so the cases include the value only a representation
// distinguishes: the negative zero.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign_bit holds for a negative element",
	"[array_floating_point][cpu]"
)
{
	check_unary<sign_bit_operation>(
		rexlib::sign_bit,
		element_value(-1),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign_bit holds for a negative zero",
	"[array_floating_point][cpu]"
)
{
	// A negative zero compares equal to a positive one, so this is what
	// separates sign_bit from a comparison against zero.
	check_unary<sign_bit_operation>(
		rexlib::sign_bit,
		element_value(-0.0),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sign_bit fails for a positive zero",
	"[array_floating_point][cpu]"
)
{
	check_unary<sign_bit_operation>(
		rexlib::sign_bit,
		element_value(0.0),
		[](auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"copysign takes the magnitude of the first element and the sign of "
	"the second",
	"[array_floating_point][cpu]"
)
{
	check_binary<copysign_operation>(
		rexlib::copysign,
		element_value(3),
		element_value(-1),
		[](auto, auto) { return -3; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"copysign discards the sign the magnitude already had",
	"[array_floating_point][cpu]"
)
{
	// Taken the other way round this would be -3, so the case pins which
	// operand each role belongs to.
	check_binary<copysign_operation>(
		rexlib::copysign,
		element_value(-3),
		element_value(1),
		[](auto, auto) { return 3; }
	);
}
