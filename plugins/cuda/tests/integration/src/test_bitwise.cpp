// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "differential/value_domain.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_not_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_or_operation.hpp>
#include <rexlib/ops/bitwise/bitwise_xor_operation.hpp>
#include <rexlib/ops/bitwise/left_shift_operation.hpp>
#include <rexlib/ops/bitwise/right_shift_operation.hpp>

#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;
using rexlib::cuda::value_domain;

namespace
{

using domain_set = elementwise_subject::domain_set;

/// The values and the counts of a type: all of them, and again with counts
/// on either side of zero and of the bits of the type, where the result
/// changes.
std::vector<domain_set> make_shift_domains(numerical_type type)
{
	const auto bits = static_cast<double>(8 * get_size(type));
	const auto low =
		value_domain::make_type_range(type).get_low() < 0.0 ? -bits : 0.0;

	return {
		domain_set(2),
		{ value_domain(), value_domain(low, 2.0 * bits) },
	};
}

/// The subjects: every bitwise operation the plugin has a program for. Their
/// results are integers and booleans, which have the bits of the CPU's.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;

	return {
		{
			std::make_shared<ops::bitwise_and_operation>(),
			10,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::bitwise_not_operation>(),
			10,
			anywhere(1),
			exactly(1),
		},
		{
			std::make_shared<ops::bitwise_or_operation>(),
			10,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::bitwise_xor_operation>(),
			10,
			anywhere(2),
			exactly(1),
		},
		{
			std::make_shared<ops::left_shift_operation>(),
			8,
			make_shift_domains,
			exactly(1),
		},
		{
			std::make_shared<ops::right_shift_operation>(),
			8,
			make_shift_domains,
			exactly(1),
		},
	};
}

} // anonymous namespace

TEST_CASE(
	"the bitwise operations should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][bitwise]"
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
	"the bitwise operations should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][bitwise]"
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
	"the bitwise operations should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][bitwise]"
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
	"the bitwise operations should agree with the CPU when they write where "
	"they read",
	"[cuda][bitwise]"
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
	"the bitwise operations should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][bitwise]"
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
