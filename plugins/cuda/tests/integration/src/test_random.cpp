// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/differential_run.hpp"
#include "elementwise/check_elementwise_agreement.hpp"
#include "elementwise/elementwise_subject.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/random/fold_in_key_operation.hpp>
#include <rexlib/ops/random/split_key_operation.hpp>

#include <cstddef>
#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_run;
using rexlib::cuda::elementwise_subject;

namespace
{

/// The subjects whose inputs broadcast: the operations on keys the plugin
/// has a program for whose outputs have the shape of their inputs. A key is
/// an integer, which has the bits of the CPU's.
std::vector<elementwise_subject> make_broadcast_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;

	return {
		{
			std::make_shared<ops::fold_in_key_operation>(),
			1,
			anywhere(2),
			exactly(1),
		},
	};
}

/// The subjects: every operation on keys the plugin has a program for.
/// split_key gives an axis of keys per key, of one key and of several, the
/// index along which is part of what it computes.
std::vector<elementwise_subject> make_subjects()
{
	const auto anywhere = elementwise_subject::anywhere;
	const auto exactly = elementwise_subject::exactly;

	auto result = make_broadcast_subjects();
	for (const std::size_t count : { 1, 5 })
	{
		result.push_back(
			{
				std::make_shared<ops::split_key_operation>(count),
				1,
				anywhere(1),
				exactly(1),
			}
		);
	}

	return result;
}

} // anonymous namespace

TEST_CASE(
	"the operations on keys should agree with the CPU on every type, "
	"wherever their operands lie",
	"[cuda][random]"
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
	"the operations on keys should agree with the CPU when an output is "
	"larger than what their inputs broadcast to",
	"[cuda][random]"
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
	// The output of split_key has exactly the shape of its key and one axis
	// more, so that there is no larger one to write into.
	const auto subjects = make_broadcast_subjects();
	cuda::check_agreement_into_larger_outputs(runner, make_span(subjects));
}

TEST_CASE(
	"the operations on keys should agree with the CPU on arrays that fill "
	"the grid and on axes beyond a kernel's",
	"[cuda][random]"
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
	"the operations on keys should agree with the CPU when they write where "
	"they read",
	"[cuda][random]"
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
	// No output of split_key has the extents of its key.
	const auto subjects = make_broadcast_subjects();
	cuda::check_agreement_in_place(runner, make_span(subjects));
}

TEST_CASE(
	"the operations on keys should agree with the CPU on every combination "
	"of the notable values of their types",
	"[cuda][random]"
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
