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
#include <rexlib/ops/trigonometric/acos_operation.hpp>
#include <rexlib/ops/trigonometric/acosh_operation.hpp>
#include <rexlib/ops/trigonometric/asin_operation.hpp>
#include <rexlib/ops/trigonometric/asinh_operation.hpp>
#include <rexlib/ops/trigonometric/atan2_operation.hpp>
#include <rexlib/ops/trigonometric/atan_operation.hpp>
#include <rexlib/ops/trigonometric/atanh_operation.hpp>
#include <rexlib/ops/trigonometric/cos_operation.hpp>
#include <rexlib/ops/trigonometric/cosh_operation.hpp>
#include <rexlib/ops/trigonometric/degrees_operation.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>
#include <rexlib/ops/trigonometric/radians_operation.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>
#include <rexlib/ops/trigonometric/sinh_operation.hpp>
#include <rexlib/ops/trigonometric/tan_operation.hpp>
#include <rexlib/ops/trigonometric/tanh_operation.hpp>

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
	// the sum of both bounds: the CPU's, and NVIDIA's, from the table of the
	// CUDA programming guide (5.6, Floating-Point Computation). The CPU's is
	// Highway's, which its unit tests hold it to, for the functions it
	// evaluates in vector form, and glibc's for the others and for the
	// arguments out of Highway's, from its table of known errors for x86_64
	// (sysdeps/x86_64/fpu/libm-test-ulps, 2.36), never above Highway's. Each
	// is given below as single and double precision.
	//
	// Half precision is computed in single precision on both sides and
	// rounded once. Their single precision results are much closer than
	// half an ULP of half precision, so the two differ by one ULP at most.
	const auto half = ulps(1);
	// A part of a complex result is then within an epsilon of the modulus,
	// and the two parts together within the square root of two of them
	// where both are subnormal.
	const auto half_parts = epsilons(2);

	// A function of a complex value is libcu++'s on the device, that of
	// the plugin's own CCCL, whose documentation gives no bound: the
	// greatest error NVIDIA found for each part, on a GPU, is in the pull
	// request of NVIDIA/cccl that wrote the function, named below by its
	// number. glibc's is in the same table as its real ones. Each is given
	// as the real and the imaginary part in single precision, then in
	// double. Neither is a guarantee: each is the greatest error its author
	// found. An ULP of a part is at most an epsilon of it in proportion, so
	// each part is within the sum of both in epsilons of itself, and the
	// modulus of the difference within the greater of the two sums in
	// epsilons of the modulus.

	// Highway: acos 2 and 2. NVIDIA: 2 and 2.
	//
	// cccl#9096: 4.77 and 4.98, 4.78 and 4.24. glibc's cacos: 2 and 2,
	// 1 and 2. The sums: 6.77 and 6.98, 5.78 and 6.24.
	const auto arc_cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(4) },
		{ half_parts, epsilons(7), epsilons(7) }
	);
	// Highway: acosh 3 and 3. NVIDIA: 4 and 3.
	//
	// cccl#7632: 5.50 and 4.07, 4.84 and 4.04. glibc's cacosh: 2 and 2,
	// 2 and 1. The sums: 7.50 and 6.07, 6.84 and 5.04.
	const auto inverse_hyperbolic_cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(7), ulps(6) },
		{ half_parts, epsilons(8), epsilons(7) }
	);
	// Highway: asin 2 and 2. NVIDIA: 2 and 2.
	//
	// The device takes the arc sine of a complex value as the inverse
	// hyperbolic sine of the value turned a quarter, turned back, so its
	// parts have the errors of the other part of that function, below:
	// 5.53 and 6.62, 5.46 and 4.87. glibc's casin: 1 and 2, 1 and 2. The
	// sums: 6.53 and 8.62, 6.46 and 6.87.
	const auto arc_sine = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(4) },
		{ half_parts, epsilons(9), epsilons(7) }
	);
	// Highway: asinh 3 and 3. NVIDIA: 3 and 3.
	//
	// cccl#6428: 6.62 and 5.53, 4.87 and 5.46. glibc's casinh: 2 and 1,
	// 2 and 1. The sums: 8.62 and 6.53, 6.87 and 6.46.
	const auto inverse_hyperbolic_sine = make_tolerances_by_precision(
		1,
		{ half, ulps(6), ulps(6) },
		{ half_parts, epsilons(9), epsilons(7) }
	);
	// Highway: atan 3 and 3. NVIDIA: 2 and 2.
	//
	// The device takes the arc tangent of a complex value as the inverse
	// hyperbolic tangent of the value turned a quarter, turned back:
	// 2.49 and 4.91, 1.90 and 4.90. glibc's catan: 1 and 1, 1 and 1. The
	// sums: 3.49 and 5.91, 2.90 and 5.90.
	const auto arc_tangent = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(5) },
		{ half_parts, epsilons(6), epsilons(6) }
	);
	// Highway states no bound for atan2: its unit tests hold it to 3 and 3.
	// NVIDIA: 3 and 2.
	const auto angle = make_tolerances_by_precision(
		1,
		{ half, ulps(6), ulps(5) }
	);
	// Highway: atanh 3 and 3. NVIDIA: 3 and 2.
	//
	// cccl#8601: 4.91 and 2.49, 4.90 and 1.90. glibc's catanh: 1 and 1,
	// 1 and 1. The sums: 5.91 and 3.49, 5.90 and 2.90.
	const auto inverse_hyperbolic_tangent = make_tolerances_by_precision(
		1,
		{ half, ulps(6), ulps(5) },
		{ half_parts, epsilons(6), epsilons(6) }
	);

	// Highway: cos 3 and 3. glibc: cosh 2 and 2. NVIDIA: cos 2 and 2, cosh
	// 2 and 1.
	//
	// cccl#8804, the hyperbolic cosine: 5.52 and 4.94, 5.07 and 3.87.
	// glibc's ccosh: 1 and 1, 1 and 1. The sums: 6.52 and 5.94, 6.07 and
	// 4.87. The device takes the cosine as the hyperbolic cosine of the
	// value turned a quarter, whose parts keep their place, and glibc's
	// ccos is 1 and 1 too.
	const auto cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(5) },
		{ half_parts, epsilons(7), epsilons(7) }
	);
	const auto hyperbolic_cosine = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(3) },
		{ half_parts, epsilons(7), epsilons(7) }
	);
	// Highway: sin 3 and 3, sinh 4 and 4. NVIDIA: sin 2 and 2, sinh 3 and
	// 2.
	//
	// cccl#8773, the hyperbolic sine: 5.57 and 4.94, 5.03 and 4.89.
	// glibc's csinh: 1 and 1, 0 and 1. The sums: 6.57 and 5.94, 5.03 and
	// 5.89. The device takes the sine as the hyperbolic sine of the value
	// turned a quarter, turned back, so its parts have the errors of the
	// other part: 4.94 and 5.57, 4.89 and 5.03. glibc's csin: 1 and 0,
	// 1 and 0. The sums: 5.94 and 5.57, 5.89 and 5.03.
	const auto sine = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(5) },
		{ half_parts, epsilons(6), epsilons(6) }
	);
	const auto hyperbolic_sine = make_tolerances_by_precision(
		1,
		{ half, ulps(7), ulps(6) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	// The sine and the cosine above, one output each, both held to the
	// bound of the cosine, the wider of the two.
	const auto sine_and_cosine = make_tolerances_by_precision(
		2,
		{ half, ulps(5), ulps(5) },
		{ half_parts, epsilons(7), epsilons(7) }
	);
	// glibc: tan 1 and 0. Highway: tanh 4 and 4. NVIDIA: tan 4 and 2, tanh
	// 2 and 1.
	//
	// cccl#9036, the hyperbolic tangent: 8.02 and 5.73, 8.32 and 5.82.
	// glibc's ctanh: 2 and 2, 2 and 2. The sums: 10.02 and 7.73, 10.32 and
	// 7.82. The device takes the tangent as the hyperbolic tangent of the
	// value turned a quarter, turned back, so its parts have the errors of
	// the other part: 5.73 and 8.02, 5.82 and 8.32. glibc's ctan: 1 and 2,
	// 1 and 2. The sums: 6.73 and 10.02, 6.82 and 10.32.
	const auto tangent = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(2) },
		{ half_parts, epsilons(11), epsilons(11) }
	);
	const auto hyperbolic_tangent = make_tolerances_by_precision(
		1,
		{ half, ulps(6), ulps(5) },
		{ half_parts, epsilons(11), epsilons(11) }
	);
	// Highway: hypot 4 and 4. NVIDIA: 3 and 2. In double precision the
	// device is an ULP above the largest finite value where the CPU gives
	// it, which is infinity.
	const auto hypotenuse = make_tolerances_by_precision(
		1,
		{ half, ulps(7), ulps(6) }
	);

	return {
		// Where the arc cosine of a complex value is pi / 2 beside an
		// imaginary part that is infinite or a NaN, the device gives a real
		// part one ULP from pi / 2 rounded, which the CPU gives, in single
		// and in double precision: 5 of the 49 notable values. Beside a
		// part that is not finite a part agrees only with itself.
		elementwise_subject(
			std::make_shared<ops::acos_operation>(),
			6,
			anywhere(1),
			arc_cosine
		).except_notable_values_of({
			numerical_type::complex_float32,
			numerical_type::complex_float64,
		}),
		{
			std::make_shared<ops::acosh_operation>(),
			6,
			anywhere(1),
			inverse_hyperbolic_cosine,
		},
		{
			std::make_shared<ops::asin_operation>(),
			6,
			anywhere(1),
			arc_sine,
		},
		{
			std::make_shared<ops::asinh_operation>(),
			6,
			anywhere(1),
			inverse_hyperbolic_sine,
		},
		{
			std::make_shared<ops::atan_operation>(),
			6,
			anywhere(1),
			arc_tangent,
		},
		{
			std::make_shared<ops::atan2_operation>(),
			3,
			anywhere(2),
			angle,
		},
		{
			std::make_shared<ops::atanh_operation>(),
			6,
			anywhere(1),
			inverse_hyperbolic_tangent,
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
		{
			std::make_shared<ops::tan_operation>(),
			6,
			anywhere(1),
			tangent,
		},
		{
			std::make_shared<ops::tanh_operation>(),
			6,
			anywhere(1),
			hyperbolic_tangent,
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

TEST_CASE(
	"the trigonometric operations should agree with the CPU on the notable "
	"values that are set apart as known to differ",
	"[cuda][trigonometric][!shouldfail]"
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
	cuda::check_agreement_on_excepted_notable_values(
		runner,
		make_span(subjects)
	);
}
