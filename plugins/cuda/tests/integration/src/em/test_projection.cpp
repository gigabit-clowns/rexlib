// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "slice_extraction_tolerance.hpp"

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/differential_run.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/value_domain.hpp"
#include "../test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::value_domain;

namespace
{

using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The two element types of the transforms.
const std::vector<numerical_type> real_types = {
	numerical_type::float32,
	numerical_type::float64,
};

/// The box, the triangle, and Kaiser-Bessel windows of 3 and 4 voxels.
const std::vector<em::gridding_window> windows = {
	em::gridding_window::nearest(),
	em::gridding_window::linear(),
	em::gridding_window::kaiser_bessel(1.5, 6.0),
	em::gridding_window::kaiser_bessel(2.0, 9.0),
};

/// An extraction: the batches of its operands and its extents.
struct extraction_shape
{
	/// The batch of the volumes.
	shape_type volume_batch;
	/// The batch of the transforms.
	shape_type transform_batch;
	/// The batch of the radial weights.
	shape_type radial_batch;
	/// The extent n of the slices.
	std::size_t slice_extent;
	/// The extent N of the volumes.
	std::size_t volume_extent;
};

/// What the operands are drawn from.
struct extraction_domains
{
	value_domain volume;
	value_domain transform;
	value_domain radial;
};

/// Values of either sign; transforms that are not rotations and send some
/// samples beyond N / 2; radial weights that are not 0.
const extraction_domains usual_domains = {
	value_domain(-1.0, 1.0),
	value_domain(-1.5, 1.5),
	value_domain(0.25, 2.0),
};

shape_type concatenate(const shape_type &batch, const shape_type &core)
{
	auto result = batch;
	result.insert(result.end(), core.begin(), core.end());
	return result;
}

/// The case of an extraction.
differential_case make_extraction_case(
	numerical_type type,
	const extraction_shape &shape,
	const em::gridding_window &window,
	const extraction_domains &domains,
	em::weight_precision precision
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto N = shape.volume_extent;
	const auto n = shape.slice_extent;
	return differential_case(
		std::make_shared<em::extract_slices_operation>(
			n,
			window,
			precision
		),
		{
			operand_specification(
				concatenate(shape.volume_batch, { N, N, N / 2 + 1 }),
				complex_type
			),
			operand_specification(
				concatenate(shape.transform_batch, { 3, 4 }),
				type
			),
			operand_specification(
				concatenate(shape.radial_batch, { n / 2 + 1 }),
				type
			),
		},
		{ domains.volume, domains.transform, domains.radial },
		{ cuda::make_slice_extraction_tolerance(n, window, precision) }
	);
}

/// Check that every extraction agrees with the CPU, for both types and
/// every window, with the assignments a maker gives.
template <typename MakeAssignments>
void check_extractions(
	const differential_run &runner,
	const std::vector<extraction_shape> &shapes,
	const std::vector<em::gridding_window> &tried_windows,
	const extraction_domains &domains,
	MakeAssignments make_assignments,
	em::weight_precision precision = em::weight_precision::exact
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : real_types)
	{
		for (const auto &window : tried_windows)
		{
			for (const auto &shape : shapes)
			{
				const auto test = make_extraction_case(
					type,
					shape,
					window,
					domains,
					precision
				);
				const auto assignments = make_assignments(test);
				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				seed += assignments.size();
			}
		}
	}
	CHECK( compared > 0 );
}

/// Every operand contiguous in device memory.
std::vector<placement_assignment> make_contiguous(
	const differential_case &test
)
{
	return {
		cuda::make_uniform_assignment(
			test,
			operand_placement(
				operand_placement::layout::contiguous,
				placement_memory::device
			)
		)
	};
}

} // anonymous namespace

TEST_CASE(
	"extract_slices should agree with the CPU wherever its operands lie",
	"[cuda][em][projection]"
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

	// Even and odd extents, padded and not; volumes broadcast against
	// transforms, and radial weights of their own.
	check_extractions(
		runner,
		{
			{ {}, { 3 }, {}, 8, 16 },
			{ {}, { 2 }, {}, 9, 17 },
			{ {}, { 2 }, {}, 7, 7 },
			{ { 2, 1 }, { 3 }, {}, 8, 8 },
			{ { 2, 1 }, { 3 }, { 2, 3 }, 6, 11 },
		},
		windows,
		usual_domains,
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"extract_slices should agree with the CPU on slices of 32 and 33",
	"[cuda][em][projection]"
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

	check_extractions(
		runner,
		{
			{ {}, { 4 }, {}, 32, 64 },
			{ {}, { 4 }, {}, 33, 63 },
			{ {}, { 4 }, {}, 32, 32 },
			{ {}, { 4 }, {}, 33, 33 },
			{ { 2, 1 }, { 3 }, {}, 32, 64 },
		},
		windows,
		usual_domains,
		make_contiguous
	);
}

TEST_CASE(
	"extract_slices should agree with the CPU on volumes whose guard planes "
	"reach -N / 2 and beyond",
	"[cuda][em][projection]"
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

	check_extractions(
		runner,
		{
			{ {}, { 8 }, {}, 4, 1 },
			{ {}, { 8 }, {}, 4, 2 },
			{ {}, { 8 }, {}, 4, 3 },
			{ {}, { 8 }, {}, 4, 4 },
			{ {}, { 8 }, {}, 5, 5 },
			{ {}, { 8 }, {}, 1, 4 },
			{ {}, { 8 }, {}, 2, 5 },
		},
		windows,
		usual_domains,
		make_contiguous
	);
}

TEST_CASE(
	"extract_slices should agree with the CPU for each tap count of a "
	"Kaiser-Bessel window",
	"[cuda][em][projection]"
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

	// Each tap count has kernels of its own: ceil(2 w) voxels, 1 to 8, the
	// widest the plugin takes.
	std::vector<em::gridding_window> every_tap_count;
	for (std::size_t taps = 1; taps <= 8; ++taps)
	{
		every_tap_count.push_back(
			em::gridding_window::kaiser_bessel(
				static_cast<double>(taps) / 2.0,
				2.0 * static_cast<double>(taps)
			)
		);
	}

	check_extractions(
		runner,
		{
			{ {}, { 3 }, {}, 12, 24 },
			{ {}, { 3 }, {}, 9, 9 },
			{ {}, { 3 }, {}, 4, 4 },
		},
		every_tap_count,
		usual_domains,
		make_contiguous
	);
}

TEST_CASE(
	"extract_slices with coarse weights should agree with the CPU within "
	"what they allow",
	"[cuda][em][projection]"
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

	// The linear window reads with the hardware's weights in complex64;
	// every other window, and complex128, weigh exactly, within the exact
	// bound. n = N and the small extents reach the voxel -N / 2 with
	// mirrored samples, which take the exact loop.
	check_extractions(
		runner,
		{
			{ {}, { 4 }, {}, 32, 64 },
			{ {}, { 4 }, {}, 33, 63 },
			{ {}, { 4 }, {}, 32, 32 },
			{ {}, { 4 }, {}, 33, 33 },
			{ { 2, 1 }, { 3 }, {}, 8, 16 },
			{ {}, { 8 }, {}, 4, 4 },
			{ {}, { 8 }, {}, 4, 2 },
			{ {}, { 8 }, {}, 5, 5 },
		},
		windows,
		usual_domains,
		make_contiguous,
		em::weight_precision::coarse
	);
}

TEST_CASE(
	"extract_slices should agree with the CPU on radial weights of 0, "
	"notable values and over an empty batch",
	"[cuda][em][projection]"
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

	SECTION( "radial weights of 0 and 1" )
	{
		check_extractions(
			runner,
			{ { {}, { 4 }, {}, 16, 32 }, { {}, { 4 }, {}, 15, 15 } },
			windows,
			{
				usual_domains.volume,
				usual_domains.transform,
				value_domain::make_whole_numbers(0.0, 1.0),
			},
			make_contiguous
		);
	}
	SECTION( "notable values in the volumes, under weights of 0 and 1" )
	{
		check_extractions(
			runner,
			{ { {}, { 4 }, {}, 8, 16 }, { {}, { 4 }, {}, 9, 9 } },
			windows,
			{
				value_domain::make_notable(),
				usual_domains.transform,
				value_domain::make_whole_numbers(0.0, 1.0),
			},
			make_contiguous
		);
	}
	SECTION( "an empty batch" )
	{
		check_extractions(
			runner,
			{
				{ {}, { 0 }, {}, 8, 16 },
				{ { 0, 1 }, { 3 }, {}, 8, 8 },
			},
			windows,
			usual_domains,
			make_contiguous
		);
	}
}
