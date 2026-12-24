// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "differential/tolerance.hpp"
#include "differential/value_domain.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/abs_operation.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divide_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>
#include <rexlib/ops/arithmetic/modulo_operation.hpp>
#include <rexlib/ops/arithmetic/multiply_operation.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>
#include <rexlib/ops/arithmetic/sign_operation.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

#include <cmath>
#include <limits>
#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

namespace
{

using domain_set = elementwise_subject::domain_set;

bool is_complex(numerical_type type) noexcept
{
	return get_category(type) == numerical_type_category::complex;
}

bool is_inexact(numerical_type type) noexcept
{
	return
		is_complex(type) ||
		get_category(type) == numerical_type_category::floating_point;
}

/// The inputs of an operation on a complex operand and a real one of its
/// precision, and types no operation takes for any other type.
std::vector<numerical_type> make_complex_by_real_types(numerical_type type)
{
	return { type, is_complex(type) ? make_real(type) : numerical_type::unknown };
}

/// The same inputs in the other order, from the type of the real one.
std::vector<numerical_type> make_real_by_complex_types(numerical_type type)
{
	const auto is_real =
		get_category(type) == numerical_type_category::floating_point;
	return { type, is_real ? make_complex(type) : numerical_type::unknown };
}

/// The dividends and divisors of a type: all of them. For integers, over
/// their whole range, and again around zero, where a quotient is large and
/// a divisor may be zero or minus one.
std::vector<domain_set> make_division_domains(numerical_type type)
{
	if (is_inexact(type))
	{
		return { domain_set(2) };
	}

	const auto range = value_domain::make_type_range(type);
	// The double after the greatest value of the range, which for 64 bit
	// integers is below the greatest of the type: no value lies between.
	const value_domain whole(
		range.get_low(),
		std::nextafter(
			range.get_high(),
			std::numeric_limits<double>::infinity()
		)
	);

	return { { whole, whole }, domain_set(2) };
}

/// The subjects: every arithmetic operation the plugin has a program for, once
/// per alternative of its type rule.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;
	// One output that is exact unless its inputs are complex, when its
	// bound is that of their precision.
	const auto exactly_unless_complex = [] (
		tolerance half_bound,
		tolerance single_bound,
		tolerance double_bound
	)
	{
		return [half_bound, single_bound, double_bound] (numerical_type type)
		{
			switch (type)
			{
			case numerical_type::complex_float16:
				return std::vector<tolerance>(1, half_bound);
			case numerical_type::complex_float32:
				return std::vector<tolerance>(1, single_bound);
			case numerical_type::complex_float64:
				return std::vector<tolerance>(1, double_bound);
			default:
				return std::vector<tolerance>(1);
			}
		};
	};

	// Below, u is half an epsilon: the greatest relative error of one
	// rounding. Every bound is to first order in u and for results that
	// neither overflow nor underflow.
	//
	// Half precision is computed in single precision on both sides and
	// rounded once. Their single precision results are much closer than
	// half an ULP of half precision, so each part of the two differs by
	// one ULP at most: an epsilon of the modulus, and the square root of
	// two of them where both parts are subnormal.
	const auto half_parts = tolerance::make_within_modulus(2);

	// The modulus is a hypot. glibc's is within 1 ULP, and NVIDIA
	// documents 3 ULP for hypotf and 2 ULP for hypot.
	const auto modulus = exactly_unless_complex(
		tolerance::make_within_ulps(1),
		tolerance::make_within_ulps(4),
		tolerance::make_within_ulps(3)
	);

	// A sign is the value over its modulus, part by part. Moduli k ULP
	// apart are within k epsilons of each other in proportion, and so are
	// the quotients, which a rounding on each side takes one epsilon
	// further.
	const auto direction = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(5),
		tolerance::make_within_modulus(4)
	);

	// The parts of a product are ac - bd and ad + bc. Each carries at most
	// u of each of its two products and u of itself, and less where the
	// compiler fuses a product into the sum, as nvcc may: together,
	// (1 + sqrt(2)) u of the modulus, since the modulus of
	// (|ac| + |bd|, |ad| + |bc|) is at most sqrt(2) |z| |w|. Two results
	// are then within 2 (1 + sqrt(2)) u, which is 2.41 epsilons.
	const auto product = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(3),
		tolerance::make_within_modulus(3)
	);

	// The device divides as z conj(w) / |w|^2: a product, (1 + sqrt(2)) u;
	// a sum of squares, 2 u; and a division, u. libgcc divides by Smith's
	// method, (a r + b, b r - a) / (c r + d) with r = c / d where
	// |c| < |d|: 2 u |r| of each part of the numerator, which is sqrt(2) u
	// of its modulus at most, and u of its sum; 2 u of the denominator;
	// and u of the division. Either is within (4 + sqrt(2)) u, so two
	// results are within 2 (4 + sqrt(2)) u, which is 5.41 epsilons.
	const auto quotient = exactly_unless_complex(
		half_parts,
		tolerance::make_within_modulus(6),
		tolerance::make_within_modulus(6)
	);

	return {
		{
			std::make_shared<ops::abs_operation>(),
			14,
			anywhere(1),
			modulus,
		},
		{
			std::make_shared<ops::add_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::divide_operation>(),
			15,
			make_division_domains,
			quotient,
		},
		{
			// One division per part, as that of two real values.
			std::make_shared<ops::divide_operation>(),
			3,
			make_complex_by_real_types,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::divmod_operation>(),
			12,
			make_division_domains,
			exactly(2),
		},
		{
			std::make_shared<ops::floor_divide_operation>(),
			12,
			make_division_domains,
			exactly(1),
		},
		{
			std::make_shared<ops::modulo_operation>(),
			12,
			make_division_domains,
			exactly(1),
		},
		{
			std::make_shared<ops::multiply_operation>(),
			16,
			anywhere(2),
			product,
		},
		{
			// One product per part, as that of two real values.
			std::make_shared<ops::multiply_operation>(),
			3,
			make_complex_by_real_types,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::multiply_operation>(),
			3,
			make_real_by_complex_types,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::negate_operation>(),
			10,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::sign_operation>(),
			14,
			anywhere(1),
			direction,
		},
		{
			std::make_shared<ops::subtract_operation>(),
			16,
			anywhere(2),
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the arithmetic operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][arithmetic]"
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
	"the arithmetic operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][arithmetic]"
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
	"the arithmetic operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][arithmetic]"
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
	"the arithmetic operations should agree with the CPU when they write "
	"where they read",
	"[cuda][arithmetic]"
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
	"the arithmetic operations should agree with the CPU on every "
	"combination of the notable values of their types",
	"[cuda][arithmetic]"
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
