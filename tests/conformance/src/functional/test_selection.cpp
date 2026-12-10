// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/selection.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/selection/clip_operation.hpp>
#include <rexlib/ops/selection/maximum_operation.hpp>
#include <rexlib/ops/selection/minimum_operation.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::result_table;
using rexlib::test::elementwise_verb_fixture;

namespace
{

const double not_a_number = std::numeric_limits<double>::quiet_NaN();

} // anonymous namespace

// The operands are zero and one wherever a case covers the whole domain,
// booleans being among the types admitted and holding only those two.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"where takes the second operand where the condition holds",
	"[array_selection]"
)
{
	// The condition is boolean whatever is being selected between, so the
	// driver builds it from the rule rather than from the swept type.
	check_ternary<where_operation>(
		rexlib::where,
		{ 1, 0 },
		{ 0, 1, 1 },
		{ 1, 0, 1 },
		[](auto c, auto x, auto y) { return c ? x : y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"where takes the third operand where the condition fails",
	"[array_selection]"
)
{
	check_ternary<where_operation>(
		rexlib::where,
		{ 0, 1 },
		{ 0, 1, 1 },
		{ 1, 0, 1 },
		[](auto c, auto x, auto y) { return c ? x : y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"clip leaves an element between the bounds alone",
	"[array_selection]"
)
{
	check_ternary<clip_operation>(
		rexlib::clip,
		{ 2, 1, 3 },
		{ 0 },
		{ 3 },
		[](auto x, auto lower, auto upper)
		{
			return std::min(std::max(x, lower), upper);
		}
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"clip brings an element above the upper bound down to it",
	"[array_selection]"
)
{
	check_ternary<clip_operation>(
		rexlib::clip,
		{ 5, 4, 7 },
		{ 0 },
		{ 3, 2 },
		[](auto x, auto lower, auto upper)
		{
			return std::min(std::max(x, lower), upper);
		}
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"clip brings an element below the lower bound up to it",
	"[array_selection]"
)
{
	check_ternary<clip_operation>(
		rexlib::clip,
		{ 0, 1 },
		{ 1, 2, 3 },
		{ 3 },
		[](auto x, auto lower, auto upper)
		{
			return std::min(std::max(x, lower), upper);
		}
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"clip with bounds that cross leaves the upper one winning",
	"[array_selection]"
)
{
	// Applying the lower bound first and the upper second, as NumPy does,
	// rather than reporting the bounds as an error.
	check_ternary<clip_operation>(
		rexlib::clip,
		{ 5, 0, 2 },
		{ 3 },
		{ 1 },
		[](auto x, auto lower, auto upper)
		{
			return std::min(std::max(x, lower), upper);
		}
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"maximum takes the larger of each pair",
	"[array_selection]"
)
{
	check_binary<maximum_operation>(
		rexlib::maximum,
		{ 0, 1 },
		{ 1, 0, 1 },
		result_table({
			{ { 0, 1 }, 1 },
			{ { 1, 0 }, 1 },
			{ { 0, 0 }, 0 },
			{ { 1, 1 }, 1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"minimum takes the smaller of each pair",
	"[array_selection]"
)
{
	check_binary<minimum_operation>(
		rexlib::minimum,
		{ 0, 1 },
		{ 1, 0, 1 },
		result_table({
			{ { 0, 1 }, 0 },
			{ { 1, 0 }, 0 },
			{ { 0, 0 }, 0 },
			{ { 1, 1 }, 1 }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"maximum and minimum propagate an unordered element from either side",
	"[array_selection]"
)
{
	// Spelled out rather than driven, because the driver compares with
	// equality and no not-a-number satisfies that.
	//
	// std::max would propagate it from one side only and std::fmax from
	// neither, either of which would leave the operation answering
	// differently depending on the order of its operands.
	auto ordinary = make_operand<float32_t>(element_value(1));
	auto unordered = make_operand<float32_t>(element_value(not_a_number));
	const const_array_ref ordinary_ref = ordinary;
	const const_array_ref unordered_ref = unordered;

	const auto larger_first =
		rexlib::maximum(unordered_ref, ordinary_ref, context, nullptr);
	const auto larger_second =
		rexlib::maximum(ordinary_ref, unordered_ref, context, nullptr);
	const auto smaller_first =
		rexlib::minimum(unordered_ref, ordinary_ref, context, nullptr);
	const auto smaller_second =
		rexlib::minimum(ordinary_ref, unordered_ref, context, nullptr);

	for (const auto value : download<float32_t>(larger_first))
	{
		CHECK( std::isnan(value) );
	}
	for (const auto value : download<float32_t>(larger_second))
	{
		CHECK( std::isnan(value) );
	}
	for (const auto value : download<float32_t>(smaller_first))
	{
		CHECK( std::isnan(value) );
	}
	for (const auto value : download<float32_t>(smaller_second))
	{
		CHECK( std::isnan(value) );
	}
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"clip propagates an unordered element through both bounds",
	"[array_selection]"
)
{
	auto unordered = make_operand<float32_t>(element_value(not_a_number));
	auto lower = make_operand<float32_t>(element_value(0));
	auto upper = make_operand<float32_t>(element_value(1));
	const const_array_ref unordered_ref = unordered;
	const const_array_ref lower_ref = lower;
	const const_array_ref upper_ref = upper;

	const auto result = rexlib::clip(
		unordered_ref, lower_ref, upper_ref, context, nullptr
	);

	for (const auto value : download<float32_t>(result))
	{
		CHECK( std::isnan(value) );
	}
}
