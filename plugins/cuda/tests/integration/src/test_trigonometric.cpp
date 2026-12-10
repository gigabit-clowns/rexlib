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
#include <rexlib/ops/trigonometric/cos_operation.hpp>
#include <rexlib/ops/trigonometric/cosh_operation.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>
#include <rexlib/ops/trigonometric/sinh_operation.hpp>

#include <cstdint>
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
	const auto epsilons = [] (std::uint64_t count)
	{
		return tolerance::make_within_modulus(count);
	};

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
	// A part of a complex result is then within an epsilon of the modulus,
	// and the two parts together within the square root of two of them
	// where both are subnormal.
	const auto half_parts = epsilons(2);

	// glibc: atan2 2 and 0. NVIDIA: 3 and 2.
	const auto angle = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(2) }
	);

	// glibc: cos 1 and 1, cosh 2 and 2. NVIDIA: cos 2 and 2, cosh 2 and 1.
	//
	// The device takes the hyperbolic cosine of a complex value as the
	// products cosh x cos y and sinh x sin y, and its cosine as the
	// hyperbolic cosine of the value turned a quarter. NVIDIA's sinh is
	// within 3 and 2 ULP and its sin within 2 and 2, and an ULP of a
	// function is at most an epsilon of it in proportion, so the second
	// product, the worse of the two, is within 3 + 2 and 2 + 2 epsilons of
	// itself and half an epsilon more for its rounding: 5.5 and 4.5.
	// glibc's ccos and ccosh are within 1 ULP of each part. The parts are
	// then within 6.5 and 5.5 epsilons of themselves, and so is the modulus
	// of the difference of the modulus.
	const auto cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(3) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	const auto hyperbolic_cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(3) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	// glibc: sin 1 and 1, sinh 2 and 2. NVIDIA: sin 2 and 2, sinh 3 and 2.
	//
	// The device takes the hyperbolic sine of a complex value as the
	// products sinh x cos y and cosh x sin y, and its sine as the
	// hyperbolic sine of the value turned a quarter. The first product, the
	// worse of the two, is the second of the hyperbolic cosine above with a
	// cosine for its sine, which has the same bound: 5.5 and 4.5 epsilons
	// of itself. glibc's csin and csinh are within 1 ULP of each part. The
	// parts are then within 6.5 and 5.5 epsilons of themselves.
	const auto sine = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(3) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	const auto hyperbolic_sine = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(4) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	// The sine and the cosine above, one output each.
	const auto sine_and_cosine = make_tolerances_by_precision(
		2,
		{ half, ulps(3), ulps(3) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	// glibc: hypot 0 and 1. NVIDIA: 3 and 2. In double precision the
	// device is an ULP above the largest finite value where the CPU gives
	// it, which is infinity.
	const auto hypotenuse = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(3) }
	);

	return {
		{
			std::make_shared<ops::atan2_operation>(),
			3,
			anywhere(2),
			angle,
		},
		{
			std::make_shared<ops::cos_operation>(),
			6,
			anywhere(1),
			cosine,
		},
		{
			std::make_shared<ops::cosh_operation>(),
			6,
			anywhere(1),
			hyperbolic_cosine,
		},
		// The product with a constant is correctly rounded.
		{
			std::make_shared<ops::degrees_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::hypot_operation>(),
			3,
			anywhere(2),
			hypotenuse,
		},
		{
			std::make_shared<ops::radians_operation>(),
			3,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::sin_operation>(),
			6,
			anywhere(1),
			sine,
		},
		{
			std::make_shared<ops::sincos_operation>(),
			6,
			anywhere(1),
			sine_and_cosine,
		},
		{
			std::make_shared<ops::sinh_operation>(),
			6,
			anywhere(1),
			hyperbolic_sine,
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
