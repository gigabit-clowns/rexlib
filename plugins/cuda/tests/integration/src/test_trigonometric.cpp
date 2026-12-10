// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "differential/tolerance.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "elementwise/precision_tolerances.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/trigonometric/atan2_operation.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;
using rexlib::cuda::make_tolerances_by_precision;
using rexlib::cuda::tolerance;

namespace
{

/// The subjects: every trigonometric operation the plugin has a program
/// for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;
	const auto ulps = tolerance::make_within_ulps;

	// A function of the mathematical library is within some ULP of the
	// correctly rounded result on either side, so the two results are within
	// the sum of both bounds: glibc's, from its table of known errors for
	// x86_64 (sysdeps/x86_64/fpu/libm-test-ulps, 2.36), and NVIDIA's, from
	// the table of the CUDA programming guide (5.6, Floating-Point
	// Computation). Each is given below as single and double precision.
	//
	// Half precision is computed in single precision on both sides and
	// rounded once. Their single precision results are much closer than
	// half an ULP of half precision, so the two differ by one ULP at most.
	const auto half = ulps(1);

	// glibc: atan2 2 and 0. NVIDIA: 3 and 2.
	const auto angle = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(2) }
	);

	return {
		{
			std::make_shared<ops::atan2_operation>(),
			3,
			anywhere(2),
			angle,
		},
		// The product with a constant is correctly rounded.
		{
			std::make_shared<ops::degrees_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::radians_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the trigonometric operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][trigonometric]"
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
	"the trigonometric operations should agree with the CPU when an output "
	"is larger than what their inputs broadcast to",
	"[cuda][trigonometric]"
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
	"the trigonometric operations should agree with the CPU on arrays that "
	"fill the grid and on axes beyond a kernel's",
	"[cuda][trigonometric]"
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
	"the trigonometric operations should agree with the CPU when they write "
	"where they read",
	"[cuda][trigonometric]"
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
	"the trigonometric operations should agree with the CPU on every "
	"combination of the notable values of their types",
	"[cuda][trigonometric]"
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
