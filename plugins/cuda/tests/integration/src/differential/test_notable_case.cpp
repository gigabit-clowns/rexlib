// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "check_agreement.hpp"
#include "differential_case.hpp"
#include "differential_run.hpp"
#include "notable_case.hpp"
#include "operand_placement.hpp"
#include "placement_assignment.hpp"
#include "placement_sweep.hpp"
#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/abs_operation.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::make_notable_case;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

TEST_CASE(
	"make_notable_case should lay each input along an axis of its own",
	"[notable_case][cpu]"
)
{
	const std::vector<numerical_type> types = {
		numerical_type::float32,
		numerical_type::float32,
	};
	const auto largest = std::numeric_limits<double>::max();
	const auto notable = value_domain::make_notable();
	const auto finite = notable.intersect(value_domain(-largest, largest));

	const auto test = make_notable_case(
		std::make_shared<ops::add_operation>(),
		make_span(types),
		{ notable, finite },
		{ tolerance() }
	);

	REQUIRE( test.get_inputs().size() == 2 );
	CHECK(
		test.get_inputs()[0] ==
		operand_specification({ 13, 1 }, numerical_type::float32)
	);
	CHECK(
		test.get_inputs()[1] ==
		operand_specification({ 1, 10 }, numerical_type::float32)
	);
	REQUIRE( test.get_outputs().size() == 1 );
	CHECK(
		test.get_outputs()[0] ==
		operand_specification({ 13, 10 }, numerical_type::float32)
	);
	CHECK( test.get_domains()[0].is_notable() );
	CHECK( test.get_domains()[1].get_high() == largest );
}

TEST_CASE(
	"make_notable_case should give the only input of an operation one axis",
	"[notable_case][cpu]"
)
{
	const std::vector<numerical_type> types = { numerical_type::int32 };

	const auto test = make_notable_case(
		std::make_shared<ops::abs_operation>(),
		make_span(types),
		{ value_domain::make_notable() },
		{ tolerance() }
	);

	REQUIRE( test.get_inputs().size() == 1 );
	CHECK(
		test.get_inputs()[0] ==
		operand_specification({ 5 }, numerical_type::int32)
	);
}

TEST_CASE(
	"make_notable_case should reject a domain that is not notable or "
	"holds no value",
	"[notable_case][cpu]"
)
{
	const std::vector<numerical_type> types = { numerical_type::uint8 };
	const auto operation = std::make_shared<ops::abs_operation>();
	const auto notable = value_domain::make_notable();

	CHECK_THROWS_AS(
		make_notable_case(
			operation,
			make_span(types),
			{ value_domain(0.0, 1.0) },
			{ tolerance() }
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		make_notable_case(
			operation,
			make_span(types),
			{ notable.intersect(value_domain(2.0, 100.0)) },
			{ tolerance() }
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		make_notable_case(
			operation,
			make_span(types),
			{ notable, notable },
			{ tolerance() }
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"a notable case should have the CPU agree with itself on every pair "
	"of values",
	"[notable_case][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const std::vector<numerical_type> types = {
		numerical_type::complex_float32,
		numerical_type::complex_float32,
	};
	const auto notable = value_domain::make_notable();
	const auto test = make_notable_case(
		std::make_shared<ops::add_operation>(),
		make_span(types),
		{ notable, notable },
		{ tolerance::make_within_modulus(1) }
	);
	const std::vector<placement_assignment> assignments = {
		cuda::make_uniform_assignment(
			test,
			operand_placement(
				operand_placement::layout::contiguous,
				operand_placement::memory::device
			)
		),
	};

	const auto compared =
		cuda::check_agreement(runner, test, make_span(assignments), 1);

	CHECK( compared == 1 );
	CHECK(
		test.get_outputs()[0] ==
		operand_specification({ 49, 49 }, numerical_type::complex_float32)
	);
}
