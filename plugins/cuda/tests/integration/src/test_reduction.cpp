// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "reduction/check_reduction_agreement.hpp"
#include "reduction/reduction_subject.hpp"
#include "reduction/sum_tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

#include <memory>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::reduction_subject;

namespace
{

/// The reductions the device computes.
std::vector<reduction_subject> make_subjects()
{
	return {
		reduction_subject(
			[] (ops::axis_list axes, bool keep_dimensions)
			{
				return std::make_shared<ops::sum_operation>(
					std::move(axes),
					keep_dimensions
				);
			},
			cuda::make_sum_tolerance,
			16
		),
	};
}

} // anonymous namespace

TEST_CASE(
	"the reductions should agree with the CPU on every type, along every "
	"set of axes, wherever their operands lie",
	"[cuda][reduction]"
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
	cuda::check_reduction_across_layouts(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU along axes without elements",
	"[cuda][reduction]"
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
	cuda::check_reduction_over_empty_axes(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU on notable values",
	"[cuda][reduction]"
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
	cuda::check_reduction_on_notable_values(runner, make_span(subjects));
}

TEST_CASE(
	"the reductions should agree with the CPU on large arrays",
	"[cuda][reduction]"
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
	const std::vector<numerical_type> types = {
		numerical_type::int8,
		numerical_type::int32,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float32,
	};
	cuda::check_reduction_on_large_arrays(
		runner,
		make_span(subjects),
		make_span(types)
	);
}
