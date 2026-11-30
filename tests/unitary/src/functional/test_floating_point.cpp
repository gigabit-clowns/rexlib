// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/floating_point.hpp>

#include <rexlib/ops/floating_point/copysign_operation.hpp>
#include <rexlib/ops/floating_point/sign_bit_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::verb_dispatch_fixture;

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sign_bit dispatches a sign_bit_operation with its single input",
	"[array_floating_point]"
)
{
	check_unary_verb<sign_bit_operation>(sign_bit);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"copysign dispatches a copysign_operation with both inputs in order",
	"[array_floating_point]"
)
{
	check_binary_verb<copysign_operation>(copysign);
}
