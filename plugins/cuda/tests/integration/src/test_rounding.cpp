// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rounding/ceil_operation.hpp>
#include <rexlib/ops/rounding/floor_operation.hpp>
#include <rexlib/ops/rounding/round_operation.hpp>
#include <rexlib/ops/rounding/trunc_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;

namespace
{

/// The subjects: every rounding operation the plugin has a program for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;

	return {
		{
			std::make_shared<ops::ceil_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::floor_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::round_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::trunc_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the rounding operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][rounding]"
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
	"the rounding operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][rounding]"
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
	"the rounding operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][rounding]"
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
	"the rounding operations should agree with the CPU when they write where "
	"they read",
	"[cuda][rounding]"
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
	"the rounding operations should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][rounding]"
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
