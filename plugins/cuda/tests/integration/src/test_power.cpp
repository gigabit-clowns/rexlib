// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "differential/tolerance.hpp"
#include "differential/value_domain.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "elementwise/precision_tolerances.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/power/abs2_operation.hpp>
#include <rexlib/ops/power/cbrt_operation.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>
#include <rexlib/ops/power/exp_operation.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>
#include <rexlib/ops/power/log10_operation.hpp>
#include <rexlib/ops/power/log1p_operation.hpp>
#include <rexlib/ops/power/log2_operation.hpp>
#include <rexlib/ops/power/log_operation.hpp>
#include <rexlib/ops/power/power_operation.hpp>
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
using rexlib::cuda::value_domain;

namespace
{

/// The bases and the exponents of a type whose powers are compared: all of
/// them but for complex ones, whose bound grows with the exponent times the
/// logarithm of the base. Those are bases in the first and the third
/// quadrant, away from zero, where the logarithm is 3.88 at most in modulus,
/// and exponents of 2.83 at most.
std::vector<elementwise_subject::domain_set>
make_power_domains(numerical_type type)
{
	if (get_category(type) != numerical_type_category::complex)
	{
		return { elementwise_subject::domain_set(2) };
	}

	return {
		{ value_domain(1.0, 8.0), value_domain(-2.0, 2.0) },
		{ value_domain(-8.0, -1.0), value_domain(-2.0, 2.0) },
	};
}

/// The subjects: every power operation the plugin has a program for.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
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
	// rounded once. The single precision results are much closer than half
	// an ULP of half precision, so the rounded ones differ by one ULP at
	// most, and not at all where single precision is correctly rounded. A
	// part of a complex result then differs by an epsilon of the modulus at
	// most, and the two parts together by the square root of two of them
	// where both are subnormal.
	const auto half = ulps(1);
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

	// glibc: cbrt 1 and 4. NVIDIA: 1 and 1.
	const auto cube_root = make_tolerances_by_precision(
		1,
		{ half, ulps(2), ulps(5) }
	);
	// Highway: exp 1 and 1. NVIDIA: 2 and 1.
	//
	// cccl#4928: 3.21 and 3.18, 2.98 and 2.86. glibc's cexp: 1 and 2,
	// 2 and 1. The sums: 4.21 and 5.18, 4.98 and 3.86. In double
	// precision the CCCL the plugin takes reduces the real part with a
	// logarithm of two that is an ULP below the one its reduction was
	// written for (NVIDIA/cccl#4955), which leaves the modulus half an
	// epsilon off for each time that logarithm goes into the real part.
	// The values drawn have a real part of 8 at most in magnitude, into
	// which it goes 12 times: 6 epsilons more, 10.98 and 9.86.
	const auto exponential = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(2) },
		{ half_parts, epsilons(6), epsilons(11) }
	);
	// Highway: exp2 2 and 2. NVIDIA: 2 and 1.
	const auto exponential_of_two = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(3) }
	);
	// Highway: expm1 4 and 4, log1p 2 and 2. NVIDIA: 1 and 1 for both.
	const auto exponential_less_one = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(5) }
	);
	const auto logarithm_of_one_more = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(3) }
	);
	// Highway: log 4 and 4. NVIDIA: 1 and 1.
	//
	// cccl#5185: 2.12 and 1.82, 2.28 and 1.69. glibc's clog: 3 and 1,
	// 3 and 1. The sums: 5.12 and 2.82, 5.28 and 2.69. Both take the real
	// part near the unit circle, where it vanishes, without cancelling, so
	// it is its own error that is bounded there too.
	const auto logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(5) },
		{ half_parts, epsilons(6), epsilons(6) }
	);
	// Highway: log10 2 and 2. NVIDIA: 2 and 1.
	//
	// The device multiplies each part of the logarithm of a complex value
	// by a constant that is within half an ULP, and the product adds half
	// an epsilon: 3.12 and 2.82, 3.28 and 2.69. glibc's clog10: 4 and 2,
	// 3 and 2. The sums: 7.12 and 4.82, 6.28 and 4.69.
	const auto decimal_logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(4), ulps(3) },
		{ half_parts, epsilons(8), epsilons(7) }
	);
	// Highway: log2 2 and 2. NVIDIA: 1 and 1.
	const auto binary_logarithm = make_tolerances_by_precision(
		1,
		{ half, ulps(3), ulps(3) }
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
	// cccl#5371: 3.41 and 3.01, 3.28 and 3.22. glibc's csqrt: 2 and 2,
	// 2 and 2. The sums: 5.41 and 5.01, 5.28 and 5.22.
	const auto square_root = make_tolerances_by_precision(
		1,
		{},
		{ half_parts, epsilons(6), epsilons(6) }
	);
	// An integer power is exact. glibc: pow 1 and 1. NVIDIA: 4 and 2.
	//
	// Both sides take the power of a complex value as the exponential of
	// w, the exponent times the logarithm of the base. A logarithm within
	// l epsilons of itself and a complex product within (1 + sqrt(2)) / 2
	// epsilons of itself (see `multiply` in test_arithmetic.cpp) leave w
	// within l + 1.21 epsilons of itself, which moves its exponential by
	// as many epsilons of the modulus times the modulus of w, and the
	// exponential adds its own. With the bounds of the logarithm and the
	// exponential above, the device is within 3.33 |w| + 3.21 and
	// 3.49 |w| + 2.98 epsilons, and glibc within 4.21 |w| + 2 in both
	// precisions. Over the domains of `make_power_domains` |w| is 10.95 at
	// most: 87.8 and 89.3 epsilons of the modulus. In double precision the
	// device's exponential is half an epsilon further off for each time
	// the logarithm of two goes into the real part of w, as above, 16
	// times at most: 97.3.
	const auto power = make_tolerances_by_precision(
		1,
		{ half, ulps(5), ulps(3) },
		{ half_parts, epsilons(88), epsilons(98) }
	);

	// A product is correctly rounded. The squared modulus of a complex value
	// is a sum of two squares, which do not cancel. The errors of the two
	// products add up to half an epsilon of it at most, which is below an
	// ULP, and to less where the device fuses one into the sum, and the sum
	// adds half an ULP: either side is within 1.5 ULP.
	const auto squared_modulus = make_tolerances_by_precision(
		1,
		{},
		{ half, ulps(3), ulps(3) }
	);

	return {
		{
			std::make_shared<ops::abs2_operation>(),
			14,
			anywhere(1),
			squared_modulus,
		},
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
			exponential_less_one,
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
			logarithm_of_one_more,
		},
		{
			std::make_shared<ops::log2_operation>(),
			3,
			anywhere(1),
			binary_logarithm,
		},
		{
			std::make_shared<ops::power_operation>(),
			14,
			make_power_domains,
			power,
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
