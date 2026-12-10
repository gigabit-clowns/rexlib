// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/logical/is_finite_operation.hpp>
#include <rexlib/ops/logical/is_inf_operation.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>
#include <rexlib/ops/logical/logical_and_operation.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>
#include <rexlib/ops/logical/logical_or_operation.hpp>
#include <rexlib/ops/logical/logical_xor_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;

namespace
{

/// The subjects: every logical operation the plugin has a program for.
/// Their results are booleans, which are those of the CPU.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;

	return {
		{
			std::make_shared<ops::is_finite_operation>(),
			6,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::is_inf_operation>(),
			6,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::is_nan_operation>(),
			6,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::logical_and_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::logical_not_operation>(),
			16,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::logical_or_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::logical_xor_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the logical operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][logical]"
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
	"the logical operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][logical]"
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
	"the logical operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][logical]"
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
	"the logical operations should agree with the CPU when they write where "
	"they read",
	"[cuda][logical]"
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
	"the logical operations should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][logical]"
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
