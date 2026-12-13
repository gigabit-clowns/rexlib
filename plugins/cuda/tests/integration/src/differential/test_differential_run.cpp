// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../test_fixture.hpp"
#include "check_agreement.hpp"
#include "differential_case.hpp"
#include "differential_run.hpp"
#include "operand_placement.hpp"
#include "output_placement.hpp"
#include "placement_assignment.hpp"
#include "placement_sweep.hpp"
#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/reduction.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_outcome;
using rexlib::cuda::differential_run;
using rexlib::cuda::input_preparation;
using rexlib::cuda::operand_placement;
using rexlib::cuda::output_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

namespace
{

using placement_memory = operand_placement::memory;

/// Check that the CPU agrees with itself over the layouts of a case.
void check_on_cpu(const differential_case &test)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const std::vector<placement_memory> memories = {
		placement_memory::device,
		placement_memory::host,
		placement_memory::foreign_host,
	};
	const auto assignments =
		cuda::make_layout_sweep(test, make_span(memories));

	const auto compared = cuda::check_agreement(
		runner,
		test,
		make_span(assignments),
		1
	);

	CHECK( compared == assignments.size() );
}

} // anonymous namespace

TEST_CASE(
	"differential_run should find the CPU in agreement with itself on add",
	"[differential_run][cpu]"
)
{
	check_on_cpu(
		differential_case(
			std::make_shared<ops::add_operation>(),
			{
				operand_specification({ 3, 5 }, numerical_type::int32),
				operand_specification({ 5 }, numerical_type::int32),
			},
			{ value_domain(), value_domain() },
			{ tolerance() }
		)
	);
}

TEST_CASE(
	"differential_run should find the CPU in agreement with itself on exp",
	"[differential_run][cpu]"
)
{
	check_on_cpu(
		differential_case(
			std::make_shared<ops::exp_operation>(),
			{ operand_specification({ 4, 3, 5 }, numerical_type::float64) },
			{ value_domain() },
			{ tolerance::make_within_ulps(0) }
		)
	);
}

TEST_CASE(
	"differential_run should find the CPU in agreement with itself on sum",
	"[differential_run][cpu]"
)
{
	check_on_cpu(
		differential_case(
			std::make_shared<ops::sum_operation>(ops::axis_list{ 1 }),
			{ operand_specification({ 4, 3, 5 }, numerical_type::float32) },
			{ value_domain() },
			{ tolerance() }
		)
	);
}

TEST_CASE(
	"differential_run should find the CPU in agreement with itself on a "
	"converting copy",
	"[differential_run][cpu]"
)
{
	check_on_cpu(
		differential_case(
			std::make_shared<ops::copy_operation>(),
			{ operand_specification({ 3, 5 }, numerical_type::float16) },
			{ operand_specification({ 3, 5 }, numerical_type::int32) },
			{ value_domain::make_type_range(numerical_type::float16) },
			{ tolerance() }
		)
	);
}

TEST_CASE(
	"differential_run should run a case whose outputs are its inputs",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const differential_case test(
		std::make_shared<ops::divmod_operation>(),
		{
			operand_specification({ 3, 5 }, numerical_type::int32),
			operand_specification({ 3, 5 }, numerical_type::int32),
		},
		{ value_domain(), value_domain(1.0, 100.0) },
		{ tolerance(), tolerance() }
	);
	const auto assignments = cuda::make_in_place_assignments(
		test,
		operand_placement(
			operand_placement::layout::strided,
			placement_memory::device
		)
	);

	const auto compared = cuda::check_agreement(
		runner,
		test,
		make_span(assignments),
		1
	);

	CHECK( assignments.size() == 6 );
	CHECK( compared == assignments.size() );
}

TEST_CASE(
	"differential_run should write an output on an input in the base of "
	"the input",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const operand_placement strided(
		operand_placement::layout::strided,
		placement_memory::device
	);
	const differential_case test(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 4, 6 }, numerical_type::float32),
			operand_specification({ 4, 6 }, numerical_type::float32),
		},
		{ value_domain(), value_domain() },
		{ tolerance() }
	);

	const auto outcome = runner.run(
		test,
		placement_assignment(
			{ output_placement::make_on_input(1) },
			{ strided, strided }
		),
		1
	);

	CHECK( outcome.get_kind() == differential_outcome::kind::compared );
	CHECK( outcome.agrees() );
}

TEST_CASE(
	"differential_run should reject an output on an input of another type "
	"or extents",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const operand_placement contiguous(
		operand_placement::layout::contiguous,
		placement_memory::device
	);
	const differential_case converting(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification({ 3 }, numerical_type::float64) },
		{ operand_specification({ 3 }, numerical_type::int32) },
		{ value_domain() },
		{ tolerance() }
	);
	const differential_case broadcasting(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 3, 5 }, numerical_type::int32),
			operand_specification({ 5 }, numerical_type::int32),
		},
		{ value_domain(), value_domain() },
		{ tolerance() }
	);

	CHECK_THROWS_AS(
		runner.run(
			converting,
			placement_assignment(
				{ output_placement::make_on_input(0) },
				{ contiguous }
			),
			1
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		runner.run(
			broadcasting,
			placement_assignment(
				{ output_placement::make_on_input(1) },
				{ contiguous, contiguous }
			),
			1
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"differential_run should tell when neither context has a program",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	// The CPU does not convert a complex value into a real one.
	const differential_case test(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification({ 3 }, numerical_type::float32) },
		{ operand_specification({ 3 }, numerical_type::complex_float32) },
		{ value_domain() },
		{ tolerance() }
	);

	const auto outcome = runner.run(
		test,
		cuda::make_uniform_assignment(
			test,
			operand_placement(
				operand_placement::layout::contiguous,
				placement_memory::device
			)
		),
		1
	);

	CHECK( outcome.get_kind() == differential_outcome::kind::unsupported );
	CHECK( outcome.agrees() );
}

TEST_CASE(
	"differential_run should reject an assignment that does not fit the "
	"case",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const operand_placement contiguous(
		operand_placement::layout::contiguous,
		placement_memory::device
	);
	const differential_case test(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification({ 3 }, numerical_type::float64) },
		{ operand_specification({ 3 }, numerical_type::int32) },
		{ value_domain() },
		{ tolerance() }
	);

	CHECK_THROWS_AS(
		runner.run(
			test,
			placement_assignment(
				{ output_placement::make_placed(contiguous) },
				{}
			),
			1
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		runner.run(
			test,
			placement_assignment(
				{ output_placement::make_allocated() },
				{ contiguous }
			),
			1
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"differential_run should work the distances of each element out from "
	"the inputs as the operation took them",
	"[differential_run][cpu]"
)
{
	using extents_type = std::vector<std::size_t>;
	std::vector<std::vector<extents_type>> seen;
	const auto bound = tolerance::make_within_distances(
		[&seen] (span<const const_array_ref> inputs)
		{
			std::vector<extents_type> shapes;
			for (const auto &input : inputs)
			{
				extents_type extents;
				input.get_descriptor().get_layout().get_extents(extents);
				shapes.push_back(extents);
			}
			seen.push_back(shapes);
			return std::vector<double>(15, 0.0);
		}
	);
	const differential_case test(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 3, 5 }, numerical_type::float32),
			operand_specification({ 5 }, numerical_type::float32),
		},
		{ value_domain(), value_domain() },
		{ bound }
	);

	check_on_cpu(test);

	const std::vector<extents_type> shapes = { { 3, 5 }, { 5 } };
	REQUIRE_FALSE( seen.empty() );
	for (const auto &shape : seen)
	{
		CHECK( shape == shapes );
	}
}

TEST_CASE(
	"differential_run should fail a case whose distances are not one per "
	"element of the output",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const differential_case test(
		std::make_shared<ops::exp_operation>(),
		{ operand_specification({ 4 }, numerical_type::float32) },
		{ value_domain() },
		{
			tolerance::make_within_distances(
				[] (span<const const_array_ref>)
				{
					return std::vector<double>(3, 0.0);
				}
			)
		}
	);

	const auto outcome = runner.run(
		test,
		cuda::make_uniform_assignment(
			test,
			operand_placement(
				operand_placement::layout::contiguous,
				placement_memory::device
			)
		),
		1
	);

	CHECK( outcome.get_kind() == differential_outcome::kind::failed );
}

TEST_CASE(
	"differential_run should prepare the values of an input from those drawn "
	"for it, once per run",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const operand_placement strided(
		operand_placement::layout::strided,
		placement_memory::device
	);
	differential_case test(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 4, 6 }, numerical_type::float32),
			operand_specification({ 4, 6 }, numerical_type::float32),
		},
		{ value_domain(), value_domain() },
		{ tolerance() }
	);
	std::size_t calls = 0;
	test.set_preparation(
		1,
		[&calls](
			const const_array_ref &values,
			const execution_context &context
		)
		{
			++calls;
			return abs(values, context);
		}
	);

	const auto outcome = runner.run(
		test,
		placement_assignment(
			{ output_placement::make_allocated() },
			{ strided, strided }
		),
		1
	);

	CHECK( outcome.get_kind() == differential_outcome::kind::compared );
	CHECK( outcome.agrees() );
	CHECK( calls == 1 );
	CHECK_FALSE( test.get_preparation(0) );
	CHECK( test.get_preparation(1) );
	CHECK_THROWS_AS( test.get_preparation(2), std::out_of_range );
	CHECK_THROWS_AS(
		test.set_preparation(2, input_preparation()),
		std::out_of_range
	);
}

TEST_CASE(
	"differential_run should fail a preparation that changes the extents of "
	"its input",
	"[differential_run][cpu]"
)
{
	const cuda::cuda_fixture fixture;
	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_cpu_context()
	);
	const operand_placement contiguous(
		operand_placement::layout::contiguous,
		placement_memory::device
	);
	differential_case test(
		std::make_shared<ops::exp_operation>(),
		{ operand_specification({ 4, 6 }, numerical_type::float32) },
		{ value_domain() },
		{ tolerance() }
	);
	test.set_preparation(
		0,
		[](const const_array_ref &values, const execution_context &context)
		{
			return sum(values, context);
		}
	);

	const auto outcome = runner.run(
		test,
		placement_assignment(
			{ output_placement::make_allocated() },
			{ contiguous }
		),
		1
	);

	CHECK( outcome.get_kind() == differential_outcome::kind::failed );
}
