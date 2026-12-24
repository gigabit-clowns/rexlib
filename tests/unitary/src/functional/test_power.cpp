// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/power.hpp>

#include <rexlib/ops/power/abs2_operation.hpp>
#include <rexlib/ops/power/cbrt_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>
#include <rexlib/ops/power/log_operation.hpp>
#include <rexlib/ops/power/log10_operation.hpp>
#include <rexlib/ops/power/log1p_operation.hpp>
#include <rexlib/ops/power/log2_operation.hpp>
#include <rexlib/ops/power/power_operation.hpp>
#include <rexlib/ops/power/reciprocal_operation.hpp>
#include <rexlib/ops/power/softmax_operation.hpp>
#include <rexlib/ops/power/sqrt_operation.hpp>
#include <rexlib/ops/power/square_operation.hpp>

#include "fixtures/verb_dispatch_fixture.hpp"

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::ops;
using rexlib::test::verb_dispatch_fixture;
using trompeloeil::_;

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"power dispatches a power_operation with both inputs in order",
	"[array_power]"
)
{
	check_binary_verb<power_operation>(power);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"square dispatches a square_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<square_operation>(square);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"abs2 dispatches an abs2_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<abs2_operation>(abs2);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"reciprocal dispatches a reciprocal_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<reciprocal_operation>(reciprocal);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"sqrt dispatches a sqrt_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<sqrt_operation>(sqrt);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"cbrt dispatches a cbrt_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<cbrt_operation>(cbrt);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"exp dispatches a exp_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<exp_operation>(exp);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"exp2 dispatches a exp2_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<exp2_operation>(exp2);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"expm1 dispatches a expm1_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<expm1_operation>(expm1);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"log dispatches a log_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<log_operation>(log);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"log2 dispatches a log2_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<log2_operation>(log2);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"log10 dispatches a log10_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<log10_operation>(log10);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"log1p dispatches a log1p_operation with its single input",
	"[array_power]"
)
{
	check_unary_verb<log1p_operation>(log1p);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"softmax dispatches a softmax_operation carrying the resolved axes",
	"[array_power]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	const std::vector<std::ptrdiff_t> axes = { -1 };

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<softmax_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH(
			axes_of<softmax_operation>(_1) == std::vector<std::size_t>{ 1 }
		);

	softmax(x, make_span(axes), context, nullptr);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"softmax without axes names every one of them",
	"[array_power]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	REQUIRE_CALL(*dispatcher, dispatch(_, _, _, _))
		.WITH( is_operation<softmax_operation>(_1) )
		.WITH( _2.size() == 1 )
		.WITH( _3.size() == 1 )
		.LR_WITH( in_session(_4) )
		.WITH(
			axes_of<softmax_operation>(_1) ==
				std::vector<std::size_t>{ 0, 1 }
		);

	softmax(x, context, nullptr);
}

TEST_CASE_METHOD(
	verb_dispatch_fixture,
	"softmax rejects an axis that names none",
	"[array_power]"
)
{
	std::shared_ptr<mock_buffer> x_storage;
	const array x_array = make_operand(x_storage);
	const const_array_ref x = x_array;

	const std::vector<std::ptrdiff_t> axes = { 7 };

	CHECK_THROWS_AS(
		softmax(x, make_span(axes), context, nullptr),
		std::out_of_range
	);
}
