// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/compare.hpp>

#include "../fixtures/elementwise_verb_fixture.hpp"

#include <rexlib/ops/compare/equal_operation.hpp>
#include <rexlib/ops/compare/greater_equal_operation.hpp>
#include <rexlib/ops/compare/greater_operation.hpp>
#include <rexlib/ops/compare/less_equal_operation.hpp>
#include <rexlib/ops/compare/less_operation.hpp>
#include <rexlib/ops/compare/not_equal_operation.hpp>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::element_value;
using rexlib::test::result_table;
using rexlib::test::elementwise_verb_fixture;

// The operands are zero and one throughout. Every admitted type holds both
// and orders them the same way, booleans included, which is what lets one
// case cover a domain reaching from bool to complex.
//
// Each result is a boolean whatever the operands were, so these also cover
// the path where an operation's output type is fixed rather than following
// its input.

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"equal holds where the elements agree",
	"[array_compare]"
)
{
	// Both parts agree, so the complex types answer the same as the rest.
	check_binary<equal_operation>(
		rexlib::equal,
		{ element_value(1, 2), 0 },
		{ element_value(1, 2), 1, 0 },
		[](auto x, auto y) { return x == y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"equal fails where the elements differ",
	"[array_compare]"
)
{
	check_binary<equal_operation>(
		rexlib::equal,
		{ 0, 1 },
		{ 1, 0, 1 },
		[](auto x, auto y) { return x == y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"not_equal holds where the elements differ",
	"[array_compare]"
)
{
	check_binary<not_equal_operation>(
		rexlib::not_equal,
		{ 0, 1 },
		{ 1, 1, 0 },
		[](auto x, auto y) { return x != y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"not_equal fails where the elements agree",
	"[array_compare]"
)
{
	check_binary<not_equal_operation>(
		rexlib::not_equal,
		{ element_value(1, 2), 0 },
		{ element_value(1, 2), 1, 0 },
		[](auto x, auto y) { return x != y; }
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"less holds where the first element is smaller",
	"[array_compare]"
)
{
	check_binary<less_operation>(
		rexlib::less,
		{ 0, 1 },
		{ 1, 0, 1 },
		result_table({
			{ { 0, 1 }, true },
			{ { 1, 0 }, false },
			{ { 0, 0 }, false },
			{ { 1, 1 }, false }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"less fails the other way round",
	"[array_compare]"
)
{
	// The operands swapped, so a symmetric comparison would answer the
	// same and this would fail.
	check_binary<less_operation>(
		rexlib::less,
		{ 1, 0 },
		{ 0, 0, 1 },
		result_table({
			{ { 0, 1 }, true },
			{ { 1, 0 }, false },
			{ { 0, 0 }, false },
			{ { 1, 1 }, false }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"less_equal holds where the elements are equal",
	"[array_compare]"
)
{
	check_binary<less_equal_operation>(
		rexlib::less_equal,
		{ 1, 0 },
		{ 1, 0, 0 },
		result_table({
			{ { 0, 1 }, true },
			{ { 1, 0 }, false },
			{ { 0, 0 }, true },
			{ { 1, 1 }, true }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"less_equal fails where the first element is larger",
	"[array_compare]"
)
{
	check_binary<less_equal_operation>(
		rexlib::less_equal,
		{ 1, 0 },
		{ 0, 1, 1 },
		result_table({
			{ { 0, 1 }, true },
			{ { 1, 0 }, false },
			{ { 0, 0 }, true },
			{ { 1, 1 }, true }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"greater holds where the first element is larger",
	"[array_compare]"
)
{
	check_binary<greater_operation>(
		rexlib::greater,
		{ 1, 0 },
		{ 0, 1, 0 },
		result_table({
			{ { 0, 1 }, false },
			{ { 1, 0 }, true },
			{ { 0, 0 }, false },
			{ { 1, 1 }, false }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"greater fails the other way round",
	"[array_compare]"
)
{
	check_binary<greater_operation>(
		rexlib::greater,
		{ 0, 1 },
		{ 1, 1, 0 },
		result_table({
			{ { 0, 1 }, false },
			{ { 1, 0 }, true },
			{ { 0, 0 }, false },
			{ { 1, 1 }, false }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"greater_equal holds where the elements are equal",
	"[array_compare]"
)
{
	check_binary<greater_equal_operation>(
		rexlib::greater_equal,
		{ 1, 0 },
		{ 1, 0, 1 },
		result_table({
			{ { 0, 1 }, false },
			{ { 1, 0 }, true },
			{ { 0, 0 }, true },
			{ { 1, 1 }, true }
		})
	);
}

TEST_CASE_METHOD(
	elementwise_verb_fixture,
	"greater_equal fails where the first element is smaller",
	"[array_compare]"
)
{
	check_binary<greater_equal_operation>(
		rexlib::greater_equal,
		{ 0, 1 },
		{ 1, 0, 0 },
		result_table({
			{ { 0, 1 }, false },
			{ { 1, 0 }, true },
			{ { 0, 0 }, true },
			{ { 1, 1 }, true }
		})
	);
}
