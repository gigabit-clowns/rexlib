// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/selection/clip_operation.hpp>
#include <rexlib/ops/selection/maximum_operation.hpp>
#include <rexlib/ops/selection/minimum_operation.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;

namespace
{

/// The subjects: every selection operation the plugin has a program for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;
	// The condition of a choice is a boolean, whatever it chooses between.
	const auto after_a_condition = [] (numerical_type type)
	{
		return std::vector<numerical_type>{
			numerical_type::boolean,
			type,
			type,
		};
	};

	return {
		{
			std::make_shared<ops::clip_operation>(),
			13,
			anywhere(3),
			exactly(1),
		},
		{
			std::make_shared<ops::maximum_operation>(),
			13,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::minimum_operation>(),
			13,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::where_operation>(),
			16,
			after_a_condition,
			anywhere(3),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the selection operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][selection]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto subjects = make_subjects();
	cuda::check_agreement_across_layouts(runner, make_span(subjects));
}

TEST_CASE(
	"the selection operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][selection]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto subjects = make_subjects();
	cuda::check_agreement_into_larger_outputs(runner, make_span(subjects));
}

TEST_CASE(
	"the selection operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][selection]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto subjects = make_subjects();
	cuda::check_agreement_on_large_arrays(runner, make_span(subjects));
}

TEST_CASE(
	"the selection operations should agree with the CPU when they write "
	"where they read",
	"[cuda][selection]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto subjects = make_subjects();
	cuda::check_agreement_in_place(runner, make_span(subjects));
}

TEST_CASE(
	"the selection operations should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][selection]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const auto subjects = make_subjects();
	cuda::check_agreement_on_notable_values(runner, make_span(subjects));
}
