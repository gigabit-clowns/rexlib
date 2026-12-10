// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/rounding.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/rounding/ceil_operation.hpp>
#include <rexlib/ops/rounding/floor_operation.hpp>
#include <rexlib/ops/rounding/round_operation.hpp>
#include <rexlib/ops/rounding/trunc_operation.hpp>

#include <cmath>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::result_table;
using rexlib::test::elementwise_verb_fixture;

// Every value here is exactly representable in every floating point type,
// float16_t included, and every result is an integer, so these compare
// exactly.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"ceil takes each element up to an integer",
	"[array_rounding]"
)
{
	check_unary<ceil_operation>(
		rexlib::ceil,
		{ 2.25, 0.5, 3 },
		[](auto x) { return std::ceil(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"ceil of a negative element goes towards zero",
	"[array_rounding]"
)
{
	check_unary<ceil_operation>(
		rexlib::ceil,
		{ -2.25, -0.75, -3 },
		[](auto x) { return std::ceil(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"floor takes each element down to an integer",
	"[array_rounding]"
)
{
	check_unary<floor_operation>(
		rexlib::floor,
		{ 2.75, 0.25, 3 },
		[](auto x) { return std::floor(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"floor of a negative element goes away from zero",
	"[array_rounding]"
)
{
	check_unary<floor_operation>(
		rexlib::floor,
		{ -2.25, -0.5, -4 },
		[](auto x) { return std::floor(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"trunc drops the fractional part of each element",
	"[array_rounding]"
)
{
	check_unary<trunc_operation>(
		rexlib::trunc,
		{ 2.75, 0.5, 1 },
		[](auto x) { return std::trunc(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"trunc of a negative element goes towards zero, unlike floor",
	"[array_rounding]"
)
{
	check_unary<trunc_operation>(
		rexlib::trunc,
		{ -2.75, -0.25, -1 },
		[](auto x) { return std::trunc(x); }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"round takes each element to the nearest integer",
	"[array_rounding]"
)
{
	check_unary<round_operation>(
		rexlib::round,
		{ 2.75, 2.25, -1.75 },
		result_table({
			{ { 2.75 }, 3 },
			{ { 2.25 }, 2 },
			{ { -1.75 }, -2 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"round sends a half to the even neighbour, not away from zero",
	"[array_rounding]"
)
{
	// std::round would give 1 here. Rounding halves to even is what NumPy
	// does, and what keeps a distribution of them from drifting upwards.
	check_unary<round_operation>(
		rexlib::round,
		{ 0.5, 2.5, -0.5 },
		result_table({
			{ { 0.5 }, 0 },
			{ { 2.5 }, 2 },
			{ { -0.5 }, -0.0 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"round sends a half up when the lower neighbour is odd",
	"[array_rounding]"
)
{
	check_unary<round_operation>(
		rexlib::round,
		{ 1.5, 3.5, -2.5 },
		result_table({
			{ { 1.5 }, 2 },
			{ { 3.5 }, 4 },
			{ { -2.5 }, -2 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"round sends a half down when the lower neighbour is even",
	"[array_rounding]"
)
{
	check_unary<round_operation>(
		rexlib::round,
		{ 2.5, 4.5, 0.5 },
		result_table({
			{ { 2.5 }, 2 },
			{ { 4.5 }, 4 },
			{ { 0.5 }, 0 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"round breaks a negative half towards the even neighbour as well",
	"[array_rounding]"
)
{
	// std::round would give -3.
	check_unary<round_operation>(
		rexlib::round,
		{ -2.5, -1.5, -0.5 },
		result_table({
			{ { -2.5 }, -2 },
			{ { -1.5 }, -2 },
			{ { -0.5 }, -0.0 }
		})
	);
}
