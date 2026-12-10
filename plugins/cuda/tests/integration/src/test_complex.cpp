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
#include <rexlib/ops/complex/angle_operation.hpp>
#include <rexlib/ops/complex/conjugate_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;
using rexlib::cuda::make_tolerances_by_precision;
using rexlib::cuda::tolerance;

namespace
{

/// The subjects: every complex operation the plugin has a program for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;
	const auto ulps = tolerance::make_within_ulps;

	// The angle of a real value is worked out without the mathematical
	// library, and has the bits of the CPU's. That of a complex value is
	// an atan2: glibc's is within 2 ULP in single precision and has no
	// known error in double (sysdeps/x86_64/fpu/libm-test-ulps, 2.36), and
	// NVIDIA's is within 3 and 2 (CUDA programming guide, 5.6). Half
	// precision is computed in single precision on both sides and rounded
	// once, so the two differ by one ULP at most.
	const auto angle = make_tolerances_by_precision(
		1,
		{},
		{ ulps(1), ulps(5), ulps(2) }
	);

	return {
		{
			std::make_shared<ops::angle_operation>(),
			6,
			anywhere(1),
			angle,
		},
		// The conjugate changes a sign.
		{
			std::make_shared<ops::conjugate_operation>(),
			14,
			anywhere(1),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the complex operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][complex]"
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
	"the complex operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][complex]"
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
	"the complex operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][complex]"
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
	"the complex operations should agree with the CPU when they write where "
	"they read",
	"[cuda][complex]"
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
	"the complex operations should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][complex]"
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
