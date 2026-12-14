// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/differential_run.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"
#include "../test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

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

/// The two types the correction takes.
const std::vector<numerical_type> correction_types = {
	numerical_type::float32,
	numerical_type::float64,
};

/// The windows: nearest, trilinear, and Kaiser-Bessel ones of a usual
/// shape, of a shape of 0, of a shape near the largest, and of a width
/// below a voxel.
const std::vector<em::gridding_window> windows = {
	em::gridding_window::nearest(),
	em::gridding_window::linear(),
	em::gridding_window::kaiser_bessel(2.0, 9.0),
	em::gridding_window::kaiser_bessel(1.5, 0.0),
	em::gridding_window::kaiser_bessel(3.0, 700.0),
	em::gridding_window::kaiser_bessel(0.25, 20.0),
};

/// A batch of volumes and the grid their frequencies are measured on.
struct volume_shape
{
	/// The extents of the batch.
	shape_type batch;
	/// The extents of a volume, along z, y and x.
	shape_type core;
	/// The grid extent of the operation.
	std::size_t grid_extent;
};

/// The case of a correction, its volumes drawn from @p domain.
differential_case make_correction_case(
	numerical_type type,
	const volume_shape &shape,
	const em::gridding_window &window,
	const value_domain &domain
)
{
	auto extents = shape.batch;
	extents.insert(extents.end(), shape.core.begin(), shape.core.end());
	return differential_case(
		std::make_shared<em::correct_gridding_3d_operation>(
			window,
			shape.grid_extent
		),
		{ operand_specification(extents, type) },
		{ domain },
		{ cuda::tolerance() }
	);
}

/// Check that every correction agrees with the CPU exactly, for both types
/// and every window, with the assignments a maker gives.
template <typename MakeAssignments>
void check_corrections(
	const differential_run &runner,
	const std::vector<volume_shape> &shapes,
	const value_domain &domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : correction_types)
	{
		for (const auto &window : windows)
		{
			for (const auto &shape : shapes)
			{
				const auto test =
					make_correction_case(type, shape, window, domain);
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

/// Values of either sign and many magnitudes.
const value_domain volume_values(-1.0e3, 1.0e3);

/// Odd and even extents, cubes and not, axes of one voxel, the grid below,
/// at and above the extent, and a batch of every rank the kernel walks,
/// with one of more than three axes the host walks.
const std::vector<volume_shape> swept_shapes = {
	{ {}, { 4, 4, 4 }, 4 },
	{ {}, { 5, 5, 5 }, 5 },
	{ {}, { 5, 6, 7 }, 12 },
	{ {}, { 1, 1, 9 }, 3 },
	{ {}, { 8, 1, 3 }, 1 },
	{ { 3 }, { 4, 5, 6 }, 8 },
	{ { 2, 3 }, { 3, 3, 3 }, 6 },
	{ { 2, 1, 2 }, { 4, 3, 2 }, 4 },
	{ { 2, 1, 1, 2 }, { 2, 3, 4 }, 7 },
};

} // anonymous namespace

TEST_CASE(
	"correct_gridding_3d should agree with the CPU wherever its operands lie",
	"[cuda][em][reconstruction]"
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

	check_corrections(
		runner,
		swept_shapes,
		volume_values,
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"correct_gridding_3d should agree with the CPU written over its volume",
	"[cuda][em][reconstruction]"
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
	const auto in_place = [] (const differential_case &test)
	{
		std::vector<placement_assignment> result;
		for (const auto layout : {
			operand_placement::layout::contiguous,
			operand_placement::layout::strided,
		})
		{
			const auto assignments = cuda::make_in_place_assignments(
				test,
				operand_placement(layout, placement_memory::device)
			);
			result.insert(result.end(), assignments.begin(), assignments.end());
		}
		return result;
	};

	check_corrections(
		runner,
		{ { { 3 }, { 4, 5, 6 }, 8 }, { {}, { 7, 7, 7 }, 7 } },
		volume_values,
		in_place
	);
}

TEST_CASE(
	"correct_gridding_3d should agree with the CPU on large volumes and "
	"batches",
	"[cuda][em][reconstruction]"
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

	check_corrections(
		runner,
		{
			{ {}, { 96, 96, 96 }, 96 },
			{ {}, { 33, 64, 130 }, 200 },
			{ { 200 }, { 8, 8, 8 }, 16 },
		},
		volume_values,
		make_contiguous
	);
}

TEST_CASE(
	"correct_gridding_3d should agree with the CPU on notable values and "
	"over an empty batch",
	"[cuda][em][reconstruction]"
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

	SECTION( "notable values" )
	{
		check_corrections(
			runner,
			{ { { 4 }, { 5, 6, 7 }, 3 } },
			value_domain::make_notable(),
			make_contiguous
		);
	}
	SECTION( "an empty batch" )
	{
		check_corrections(
			runner,
			{ { { 0 }, { 4, 4, 4 }, 4 }, { { 3, 0 }, { 2, 3, 4 }, 4 } },
			volume_values,
			make_contiguous
		);
	}
}
