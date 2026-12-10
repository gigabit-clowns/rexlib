// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/trigonometric.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/trigonometric/acos_operation.hpp>
#include <rexlib/ops/trigonometric/acosh_operation.hpp>
#include <rexlib/ops/trigonometric/asin_operation.hpp>
#include <rexlib/ops/trigonometric/asinh_operation.hpp>
#include <rexlib/ops/trigonometric/atan2_operation.hpp>
#include <rexlib/ops/trigonometric/atan_operation.hpp>
#include <rexlib/ops/trigonometric/atanh_operation.hpp>
#include <rexlib/ops/trigonometric/cos_operation.hpp>
#include <rexlib/ops/trigonometric/cosh_operation.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>
#include <rexlib/ops/trigonometric/sinh_operation.hpp>
#include <rexlib/ops/trigonometric/tan_operation.hpp>
#include <rexlib/ops/trigonometric/tanh_operation.hpp>

#include <cmath>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::comparison_mode;
using rexlib::test::element_value;
using rexlib::test::elementwise_verb_fixture;

// None of these has a correctly rounded result guaranteed by IEEE-754, so
// they are compared within a tolerance for their element type. The inputs
// are real, which for a complex operand means a point on the real axis and
// therefore a result whose imaginary part is zero.
//
// Every verb is named with its namespace: <cmath> puts a function of the
// same name in the global one, and naming a verb rather than calling it
// cannot be resolved by its arguments.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sin takes the sine of each element",
	"[array_trigonometric]"
)
{
	check_unary<sin_operation>(
		rexlib::sin,
		{ 1, -0.5, 2.5 },
		[](auto x) { return std::sin(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"cos takes the cosine of each element",
	"[array_trigonometric]"
)
{
	check_unary<cos_operation>(
		rexlib::cos,
		{ 1, -0.5, 2.5 },
		[](auto x) { return std::cos(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"tan takes the tangent of each element",
	"[array_trigonometric]"
)
{
	check_unary<tan_operation>(
		rexlib::tan,
		{ 1, -0.5, 0.25 },
		[](auto x) { return std::tan(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"asin takes the arc sine of each element",
	"[array_trigonometric]"
)
{
	check_unary<asin_operation>(
		rexlib::asin,
		{ 0.5, -0.25, 0.75 },
		[](auto x) { return std::asin(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"acos takes the arc cosine of each element",
	"[array_trigonometric]"
)
{
	check_unary<acos_operation>(
		rexlib::acos,
		{ 0.5, -0.25, 0.75 },
		[](auto x) { return std::acos(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"atan takes the arc tangent of each element",
	"[array_trigonometric]"
)
{
	check_unary<atan_operation>(
		rexlib::atan,
		{ 1, -2, 0.5 },
		[](auto x) { return std::atan(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sinh takes the hyperbolic sine of each element",
	"[array_trigonometric]"
)
{
	check_unary<sinh_operation>(
		rexlib::sinh,
		{ 1, -0.5, 2 },
		[](auto x) { return std::sinh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"cosh takes the hyperbolic cosine of each element",
	"[array_trigonometric]"
)
{
	check_unary<cosh_operation>(
		rexlib::cosh,
		{ 1, -0.5, 2 },
		[](auto x) { return std::cosh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"tanh takes the hyperbolic tangent of each element",
	"[array_trigonometric]"
)
{
	check_unary<tanh_operation>(
		rexlib::tanh,
		{ 1, -0.5, 2 },
		[](auto x) { return std::tanh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"asinh takes the inverse hyperbolic sine of each element",
	"[array_trigonometric]"
)
{
	check_unary<asinh_operation>(
		rexlib::asinh,
		{ 1, -2, 0.5 },
		[](auto x) { return std::asinh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"acosh takes the inverse hyperbolic cosine of each element",
	"[array_trigonometric]"
)
{
	check_unary<acosh_operation>(
		rexlib::acosh,
		{ 2, 1.5, 3 },
		[](auto x) { return std::acosh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"atanh takes the inverse hyperbolic tangent of each element",
	"[array_trigonometric]"
)
{
	check_unary<atanh_operation>(
		rexlib::atanh,
		{ 0.5, -0.25, 0.75 },
		[](auto x) { return std::atanh(x); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"atan2 takes the ordinate first, so a zero abscissa gives a right angle",
	"[array_trigonometric]"
)
{
	// Deliberately asymmetric: were the operands taken the other way round
	// this would be zero rather than a quarter turn.
	check_binary<atan2_operation>(
		rexlib::atan2,
		{ 1, -1, 0.5 },
		{ 0, 2 },
		[](auto x, auto y) { return std::atan2(x, y); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"hypot takes the length of the hypotenuse of each pair",
	"[array_trigonometric]"
)
{
	check_binary<hypot_operation>(
		rexlib::hypot,
		{ 3, 5, 1 },
		{ 4, 12 },
		[](auto x, auto y) { return std::hypot(x, y); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"degrees converts each element out of radians",
	"[array_trigonometric]"
)
{
	check_unary<degrees_operation>(
		rexlib::degrees,
		{ 1, -0.5, 2 },
		[](auto x) { return x * (180.0 / 3.141592653589793); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"radians converts each element into radians",
	"[array_trigonometric]"
)
{
	check_unary<radians_operation>(
		rexlib::radians,
		{ 180, -90, 45 },
		[](auto x) { return x * (3.141592653589793 / 180.0); },
		comparison_mode::approximate
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"sincos gives the sine and the cosine of each element in that order",
	"[array_trigonometric]"
)
{
	check_unary_pair<sincos_operation>(
		rexlib::sincos,
		{ 1, -0.5, 2.5 },
		[](auto x) { return std::sin(x); },
		[](auto x) { return std::cos(x); },
		comparison_mode::approximate
	);
}
