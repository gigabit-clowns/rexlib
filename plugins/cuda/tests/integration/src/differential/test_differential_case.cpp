// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential_case.hpp"
#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>
#include <rexlib/ops/assignment/fill_operation.hpp>

#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

TEST_CASE(
	"differential_case should deduce the outputs of an operation",
	"[differential_case][cpu]"
)
{
	const differential_case test(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 3, 5 }, numerical_type::float32),
			operand_specification({ 5 }, numerical_type::float32),
		},
		{ value_domain(), value_domain(-1.0, 1.0) },
		{ tolerance() }
	);

	REQUIRE( test.get_outputs().size() == 1 );
	CHECK(
		test.get_outputs()[0] ==
		operand_specification({ 3, 5 }, numerical_type::float32)
	);
	CHECK( test.are_outputs_deduced() );
	CHECK( test.get_inputs().size() == 2 );
	CHECK( test.get_domains()[1].get_high() == 1.0 );
	CHECK( test.get_tolerances().size() == 1 );
	CHECK(
		test.describe() ==
		"rexlib.ops.add: float32 {3, 5}, float32 {5} -> float32 {3, 5}"
	);
}

TEST_CASE(
	"differential_case should keep the outputs it is given",
	"[differential_case][cpu]"
)
{
	const differential_case test(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification({ 4 }, numerical_type::float64) },
		{ operand_specification({ 4 }, numerical_type::int32) },
		{ value_domain() },
		{ tolerance() }
	);

	CHECK( test.get_outputs()[0].get_data_type() == numerical_type::float64 );
	CHECK_FALSE( test.are_outputs_deduced() );
}

TEST_CASE(
	"differential_case should reject operands the operation rejects",
	"[differential_case][cpu]"
)
{
	CHECK_THROWS_AS(
		differential_case(
			std::make_shared<ops::add_operation>(),
			{
				operand_specification({ 3 }, numerical_type::float32),
				operand_specification({ 3 }, numerical_type::int32),
			},
			{ value_domain(), value_domain() },
			{ tolerance() }
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		differential_case(
			std::make_shared<ops::copy_operation>(),
			{ operand_specification({ 2 }, numerical_type::int32) },
			{ operand_specification({ 3 }, numerical_type::int32) },
			{ value_domain() },
			{ tolerance() }
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"differential_case should reject counts that do not match the "
	"operation's",
	"[differential_case][cpu]"
)
{
	CHECK_THROWS_AS(
		differential_case(
			std::make_shared<ops::copy_operation>(),
			{ operand_specification({ 3 }, numerical_type::int32) },
			{},
			{ tolerance() }
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		differential_case(
			std::make_shared<ops::copy_operation>(),
			{ operand_specification({ 3 }, numerical_type::int32) },
			{ value_domain() },
			{}
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		differential_case(
			nullptr,
			{},
			{},
			{}
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"differential_case should ask for the outputs the operation does not "
	"deduce",
	"[differential_case][cpu]"
)
{
	const auto fill = std::make_shared<ops::fill_operation>(scalar_value(1));

	CHECK_THROWS_AS(
		differential_case(fill, {}, {}, { tolerance() }),
		std::invalid_argument
	);
	CHECK_NOTHROW(
		differential_case(
			fill,
			{ operand_specification({ 2 }, numerical_type::int8) },
			{},
			{},
			{ tolerance() }
		)
	);
}
