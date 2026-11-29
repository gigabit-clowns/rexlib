// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/logical.hpp>

#include "fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/logical/is_finite_operation.hpp>
#include <rexlib/ops/logical/is_inf_operation.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>
#include <rexlib/ops/logical/logical_and_operation.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>
#include <rexlib/ops/logical/logical_or_operation.hpp>
#include <rexlib/ops/logical/logical_xor_operation.hpp>

#include <limits>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::elementwise_verb_fixture;

namespace
{

const double not_a_number = std::numeric_limits<double>::quiet_NaN();
const double infinity = std::numeric_limits<double>::infinity();

} // anonymous namespace

// These accept every numerical type, reading each element as true when it
// differs from the zero of its own type, and answer with a boolean.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_and holds where both elements are true",
	"[array_logical][cpu]"
)
{
	check_binary<logical_and_operation>(
		rexlib::logical_and,
		element_value(1),
		element_value(1),
		[](auto, auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_and fails where one element is false",
	"[array_logical][cpu]"
)
{
	check_binary<logical_and_operation>(
		rexlib::logical_and,
		element_value(1),
		element_value(0),
		[](auto, auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_or holds where one element is true",
	"[array_logical][cpu]"
)
{
	check_binary<logical_or_operation>(
		rexlib::logical_or,
		element_value(0),
		element_value(1),
		[](auto, auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_or fails where both elements are false",
	"[array_logical][cpu]"
)
{
	check_binary<logical_or_operation>(
		rexlib::logical_or,
		element_value(0),
		element_value(0),
		[](auto, auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_xor holds where exactly one element is true",
	"[array_logical][cpu]"
)
{
	check_binary<logical_xor_operation>(
		rexlib::logical_xor,
		element_value(0),
		element_value(1),
		[](auto, auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_xor fails where both elements are true",
	"[array_logical][cpu]"
)
{
	// This is what separates it from logical_or.
	check_binary<logical_xor_operation>(
		rexlib::logical_xor,
		element_value(1),
		element_value(1),
		[](auto, auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_not holds where the element is false",
	"[array_logical][cpu]"
)
{
	check_unary<logical_not_operation>(
		rexlib::logical_not,
		element_value(0),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"logical_not fails where the element is true",
	"[array_logical][cpu]"
)
{
	check_unary<logical_not_operation>(
		rexlib::logical_not,
		element_value(1),
		[](auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"a complex element is true when only its imaginary part is",
	"[array_logical][cpu]"
)
{
	// The zero of a complex type is the origin, so a number off the real
	// axis is true however small its real part.
	check_unary<logical_not_operation, complex_type_domain>(
		rexlib::logical_not,
		element_value(0, 2),
		[](auto) { return false; }
	);
}

// These report on the representation of a number rather than on its
// magnitude, so the cases are built from the values that only a
// representation distinguishes: the infinities and the not-a-numbers.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_nan holds for an element that is not a number",
	"[array_logical][cpu]"
)
{
	// A complex operand takes it as its real part, and a complex number
	// with such a part is not a number either, so one case covers both.
	check_unary<is_nan_operation>(
		rexlib::is_nan,
		element_value(not_a_number),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_nan fails for an ordinary element",
	"[array_logical][cpu]"
)
{
	check_unary<is_nan_operation>(
		rexlib::is_nan,
		element_value(1),
		[](auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_nan holds when only the imaginary part is not a number",
	"[array_logical][cpu]"
)
{
	check_unary<is_nan_operation, complex_type_domain>(
		rexlib::is_nan,
		element_value(0, not_a_number),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_inf holds for an infinite element",
	"[array_logical][cpu]"
)
{
	check_unary<is_inf_operation>(
		rexlib::is_inf,
		element_value(infinity),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_inf fails for an element that is not a number",
	"[array_logical][cpu]"
)
{
	// Neither finite nor infinite, which is what keeps is_inf from being
	// the negation of is_finite.
	check_unary<is_inf_operation>(
		rexlib::is_inf,
		element_value(not_a_number),
		[](auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_finite holds for an ordinary element",
	"[array_logical][cpu]"
)
{
	check_unary<is_finite_operation>(
		rexlib::is_finite,
		element_value(1),
		[](auto) { return true; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_finite fails for an infinite element",
	"[array_logical][cpu]"
)
{
	check_unary<is_finite_operation>(
		rexlib::is_finite,
		element_value(infinity),
		[](auto) { return false; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"is_finite fails when only the imaginary part is infinite",
	"[array_logical][cpu]"
)
{
	// Both parts must be finite, unlike is_nan and is_inf, which need
	// only one part to answer.
	check_unary<is_finite_operation, complex_type_domain>(
		rexlib::is_finite,
		element_value(0, infinity),
		[](auto) { return false; }
	);
}
