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
#include <rexlib/ops/power/cbrt_operation.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>
#include <rexlib/ops/power/log10_operation.hpp>
#include <rexlib/ops/power/log1p_operation.hpp>
#include <rexlib/ops/power/log2_operation.hpp>
#include <rexlib/ops/power/log_operation.hpp>
#include <rexlib/ops/power/reciprocal_operation.hpp>
#include <rexlib/ops/power/sqrt_operation.hpp>
#include <rexlib/ops/power/square_operation.hpp>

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

/// The subjects: every power operation the plugin has a program for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto ulps = tolerance::make_within_ulps;
	const auto epsilons = [] (std::uint64_t count)
	{
		return tolerance::make_within_modulus(count);
	};
	const auto epsilons_or_of_one = [] (std::uint64_t count)
	{
		return tolerance::make_within_modulus(count, 1.0);
	};

	// A function of the mathematical library is within some ULP of the
	// correctly rounded result on either side, so the two results are within
	// the sum of both bounds: glibc's, from its table of known errors for
	// x86_64 (sysdeps/x86_64/fpu/libm-test-ulps, 2.36), and NVIDIA's, from
	// the table of the CUDA programming guide (5.6, Floating-Point
	// Computation). Each is given below as single and double precision.
	//
	// Half precision is computed in single precision on both sides and
	// rounded once. The single precision results are much closer than half
	// an ULP of half precision, so the rounded ones differ by one ULP at
	// most, and not at all where single precision is correctly rounded. A
	// part of a complex result then differs by an epsilon of the modulus at
	// most, and the two parts together by the square root of two of them
	// where both are subnormal.
	const auto half = ulps(1);
	const auto half_parts = epsilons(2);

	// glibc: cbrt 1 and 4. NVIDIA: 1 and 1.
	const auto cube_root = make_tolerances_by_precision(
		1,
		{ half, ulps(2), ulps(5) }
	);
	// glibc: exp 1 and 1. NVIDIA: 2 and 1.
	//
	// A part of a complex exponential is the product of the exponential of
	// the real part and the cosine or the sine of the imaginary one on the
	// device: 2 and 1 ULP of the first, 2 and 2 of the second, both of
	// which an ULP of is at most an epsilon in proportion, and half an
	// epsilon of the product, 4.5 and 3.5 epsilons of the part. glibc's
	// cexp is within 2 ULP of each part. The parts are then within 6.5 and
	// 5.5 epsilons of themselves, and so is the modulus of the difference
	// of the modulus.
	const auto exponential = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(2) },
		{ half_parts, epsilons(7), epsilons(6) }
	);
	// glibc: exp2 1 and 1. NVIDIA: 2 and 1.
	const auto exponential_of_two = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(2) }
	);
	// glibc: expm1 1 and 1, log1p 1 and 1. NVIDIA: 1 and 1 for both.
	const auto near_zero = make_tolerances_by_precision(
		1,
		{ half, ulps(2), ulps(2) }
	);
	// glibc: log 1 and 1. NVIDIA: 1 and 1.
	//
	// The device takes the logarithm of a complex value as that of its
	// modulus beside its argument. The modulus is a hypot, within 3 and 2
	// ULP, which moves its logarithm by as many epsilons whatever the
	// result is, and the logarithm adds 1 ULP of itself. The argument is an
	// atan2, within 3 and 2 ULP. glibc's clog is within 3 ULP of the real
	// part and 1 of the imaginary one. So the real parts are within 3 and 2
	// epsilons and 4 of themselves, and the imaginary ones within 4 and 3
	// of themselves: 7 and 6 epsilons of the modulus where it is above one,
	// and of one below, where the result is near zero and only its
	// absolute error is bounded. In half precision the first term is far
	// below an epsilon.
	const auto logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(2), ulps(2) },
		{
			epsilons_or_of_one(2),
			epsilons_or_of_one(7),
			epsilons_or_of_one(6),
		}
	);
	// glibc: log10 2 and 2. NVIDIA: 2 and 1.
	//
	// The device divides the logarithm of a complex value by that of ten,
	// which is within 1 ULP, part by part, each division adding half an
	// epsilon: the bounds above over the logarithm of ten, 1.3 and 0.9
	// epsilons, and 2.5 epsilons of the real part, 4.5 and 3.5 of the
	// imaginary one. glibc's clog10 is within 4 and 3 ULP of the real part
	// and 2 of the imaginary one. Together, 7.8 and 6.4 epsilons of the
	// modulus or of one.
	const auto decimal_logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(3) },
		{
			epsilons_or_of_one(2),
			epsilons_or_of_one(8),
			epsilons_or_of_one(7),
		}
	);
	// glibc: log2 1 and 2. NVIDIA: 1 and 1.
	const auto binary_logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(2), ulps(3) }
	);
	// A division is correctly rounded. The reciprocal of a complex value is
	// a complex division, whose bound is that of `divide` (see
	// test_arithmetic.cpp): (4 + sqrt(2)) u on either side, u being half an
	// epsilon.
	const auto reciprocal = make_tolerances_by_precision(
		1,
		{},
		{ half_parts, epsilons(6), epsilons(6) }
	);
	// A product is correctly rounded. The square of a complex value is a
	// complex product, whose bound is that of `multiply` (see
	// test_arithmetic.cpp): (1 + sqrt(2)) u on either side.
	const auto square = make_tolerances_by_precision(
		1,
		{},
		{ half_parts, epsilons(3), epsilons(3) }
	);
	// A square root is correctly rounded.
	//
	// The device takes the root of a complex value in polar form: the root
	// of its modulus at half its argument. The modulus is a hypot, within
	// 3 and 2 ULP, of which the root keeps half and adds half an epsilon:
	// 2 and 1.5 epsilons along the result. The argument is an atan2, within
	// 3 and 2 ULP of an angle of pi at most, so half of it is off by 1.5 pi
	// and pi epsilons, which is as much of the modulus across the result.
	// The cosine and the sine are within 2 ULP and their product with the
	// modulus adds half an epsilon. Together, 9.3 and 7.2 epsilons of the
	// modulus. glibc's csqrt is within 2 ULP of each part.
	const auto square_root = make_tolerances_by_precision(
		1,
		{},
		{ half_parts, epsilons(12), epsilons(10) }
	);

	return {
		{
			std::make_shared<ops::cbrt_operation>(),
			3,
			anywhere(1),
			cube_root,
		},
		{
			std::make_shared<ops::exp_operation>(),
			6,
			anywhere(1),
			exponential,
		},
		{
			std::make_shared<ops::exp2_operation>(),
			3,
			anywhere(1),
			exponential_of_two,
		},
		{
			std::make_shared<ops::expm1_operation>(),
			3,
			anywhere(1),
			near_zero,
		},
		{
			std::make_shared<ops::log_operation>(),
			6,
			anywhere(1),
			logarithm,
		},
		{
			std::make_shared<ops::log10_operation>(),
			6,
			anywhere(1),
			decimal_logarithm,
		},
		{
			std::make_shared<ops::log1p_operation>(),
			3,
			anywhere(1),
			near_zero,
		},
		{
			std::make_shared<ops::log2_operation>(),
			3,
			anywhere(1),
			binary_logarithm,
		},
		{
			std::make_shared<ops::reciprocal_operation>(),
			6,
			anywhere(1),
			reciprocal,
		},
		{
			std::make_shared<ops::square_operation>(),
			14,
			anywhere(1),
			square,
		},
		{
			std::make_shared<ops::sqrt_operation>(),
			6,
			anywhere(1),
			square_root,
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the power operations should agree with the CPU on every type, wherever "
	"their operands lie",
	"[cuda][power]"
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
	"the power operations should agree with the CPU when an output is larger "
	"than what their inputs broadcast to",
	"[cuda][power]"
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
	"the power operations should agree with the CPU on arrays that fill the "
	"grid and on axes beyond a kernel's",
	"[cuda][power]"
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
	"the power operations should agree with the CPU when they write where "
	"they read",
	"[cuda][power]"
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
	"the power operations should agree with the CPU on every combination of "
	"the notable values of their types",
	"[cuda][power]"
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
