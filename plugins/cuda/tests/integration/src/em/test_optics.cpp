// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/differential_run.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/value_domain.hpp"
#include "../test_fixture.hpp"
#include "ctf_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/optics/ctf_1d_operation.hpp>
#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <boost/math/constants/constants.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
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
using parameter_range = std::pair<double, double>;

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The two types a CTF takes.
const std::vector<numerical_type> ctf_types = {
	numerical_type::float32,
	numerical_type::float64,
};

/// Optics: 300 kV, 200 kV and 100 kV, with their spherical aberrations
/// and amplitude contrasts.
const std::vector<em::ctf_optics> optics_list = {
	em::ctf_optics(300.0, 2.7, 0.1),
	em::ctf_optics(200.0, 2.0, 0.07),
	em::ctf_optics(100.0, 1.4, 0.0),
};

/// Pixel sizes, in angstroms.
const std::vector<double> pixel_sizes = { 0.5, 1.06, 3.2 };

/// The ranges of the parameters of one dimension: the defocus, in
/// angstroms, and the phase shift, in radians.
std::vector<parameter_range> list_1d_ranges()
{
	const auto pi = boost::math::constants::pi<double>();
	return { { 0.0, 5.0e4 }, { 0.0, pi } };
}

/// The ranges of the parameters of two dimensions: the two defoci, the
/// angle of the astigmatism and the phase shift.
std::vector<parameter_range> list_2d_ranges()
{
	const auto pi = boost::math::constants::pi<double>();
	return { { 0.0, 5.0e4 }, { 0.0, 5.0e4 }, { -pi, pi }, { 0.0, pi } };
}

/// Map the values drawn from [0, 1] for the parameters, along the last
/// axis, onto their ranges, on the host.
cuda::input_preparation make_parameter_preparation(
	std::vector<parameter_range> ranges
)
{
	return [ranges = std::move(ranges)]
		(const const_array_ref &values, const execution_context &context)
	{
		shape_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto type = values.get_descriptor().get_data_type();
		auto result = empty(
			make_contiguous_array_descriptor(make_span(extents), type),
			memory_resource_affinity::host,
			context
		);
		transfer_copy(values, memory_resource_affinity::host, context, &result);
		std::size_t count = 1;
		for (const auto extent : extents)
		{
			count *= extent;
		}
		auto *data = get_host_data(array_ref(result));
		for (std::size_t i = 0; i < count; ++i)
		{
			const auto &range = ranges[i % ranges.size()];
			const auto scale = range.second - range.first;
			if (type == numerical_type::float32)
			{
				auto &value = static_cast<float*>(data)[i];
				value = static_cast<float>(
					range.first + scale * static_cast<double>(value)
				);
			}
			else
			{
				auto &value = static_cast<double*>(data)[i];
				value = range.first + scale * value;
			}
		}
		return result;
	};
}

/// A CTF of some rank over a batch of parameters.
struct ctf_shape
{
	/// The extents of the batch.
	shape_type batch;
	/// The number of samples along each axis of an image.
	std::size_t extent;
};

/// The case of a CTF of a rank, with its parameters drawn from their
/// ranges, or from the notable values when @p is_notable.
differential_case make_ctf_case(
	std::size_t rank,
	numerical_type type,
	const ctf_shape &shape,
	const em::ctf_optics &optics,
	double pixel_size,
	bool is_notable
)
{
	std::shared_ptr<const operation> operation;
	if (rank == 1)
	{
		operation = std::make_shared<em::ctf_1d_operation>(
			shape.extent,
			optics,
			pixel_size
		);
	}
	else
	{
		operation = std::make_shared<em::ctf_2d_operation>(
			shape.extent,
			optics,
			pixel_size
		);
	}
	auto parameters = shape.batch;
	parameters.push_back(rank == 1 ? 2 : 4);

	differential_case result(
		std::move(operation),
		{ operand_specification(parameters, type) },
		{ is_notable ? value_domain::make_notable() : value_domain(0.0, 1.0) },
		{
			cuda::make_ctf_tolerance(
				type,
				rank,
				shape.extent,
				optics,
				pixel_size
			)
		}
	);
	if (!is_notable)
	{
		result.set_preparation(
			0,
			make_parameter_preparation(
				rank == 1 ? list_1d_ranges() : list_2d_ranges()
			)
		);
	}
	return result;
}

/// Check that every CTF of a rank agrees with the CPU for both types, every
/// optics and every pixel size, with the assignments a maker gives.
template <typename MakeAssignments>
void check_ctfs(
	const differential_run &runner,
	std::size_t rank,
	const std::vector<ctf_shape> &shapes,
	bool is_notable,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : ctf_types)
	{
		for (const auto &optics : optics_list)
		{
			for (const auto pixel_size : pixel_sizes)
			{
				for (const auto &shape : shapes)
				{
					const auto test = make_ctf_case(
						rank,
						type,
						shape,
						optics,
						pixel_size,
						is_notable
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

/// Odd and even extents, a single sample, and a batch of every rank the
/// kernel walks, with one of more than three axes the host walks.
const std::vector<ctf_shape> swept_shapes = {
	{ { 5 }, 1 },
	{ { 5 }, 2 },
	{ { 5 }, 3 },
	{ { 7 }, 64 },
	{ { 7 }, 65 },
	{ {}, 256 },
	{ { 3, 4 }, 6 },
	{ { 2, 3, 2 }, 5 },
	{ { 2, 1, 3, 2 }, 4 },
};

} // anonymous namespace

TEST_CASE(
	"ctf_1d and ctf_2d should agree with the CPU wherever their operands lie",
	"[cuda][em][optics]"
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
	const auto sweep = [] (const differential_case &test)
	{
		return cuda::make_layout_sweep(test, make_span(device_memories));
	};

	SECTION( "ctf_1d" )
	{
		check_ctfs(runner, 1, swept_shapes, false, sweep);
	}
	SECTION( "ctf_2d" )
	{
		check_ctfs(runner, 2, swept_shapes, false, sweep);
	}
}

TEST_CASE(
	"ctf_1d and ctf_2d should agree with the CPU on large spectra and "
	"batches",
	"[cuda][em][optics]"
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

	SECTION( "ctf_1d" )
	{
		check_ctfs(
			runner,
			1,
			{
				{ { 1000 }, 256 },
				{ { 3 }, 4096 },
				{ { 20000 }, 2 },
				// A block rebuilds the maps of many groups of signals.
				{ { 500000 }, 2 },
			},
			false,
			make_contiguous
		);
	}
	SECTION( "ctf_2d" )
	{
		check_ctfs(
			runner,
			2,
			{
				{ {}, 4096 },
				{ { 50 }, 256 },
				{ { 3000 }, 8 },
				// A block rebuilds the maps of many groups of images.
				{ { 100000 }, 8 },
			},
			false,
			make_contiguous
		);
	}
}

TEST_CASE(
	"ctf_1d and ctf_2d should agree with the CPU on notable parameters",
	"[cuda][em][optics]"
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
	const std::vector<ctf_shape> shapes = { { { 40 }, 8 }, { { 40 }, 9 } };

	SECTION( "ctf_1d" )
	{
		check_ctfs(runner, 1, shapes, true, make_contiguous);
	}
	SECTION( "ctf_2d" )
	{
		check_ctfs(runner, 2, shapes, true, make_contiguous);
	}
}

TEST_CASE(
	"ctf_1d and ctf_2d should agree with the CPU over an empty batch",
	"[cuda][em][optics]"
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
	const std::vector<ctf_shape> shapes = { { { 0 }, 8 }, { { 3, 0 }, 5 } };

	SECTION( "ctf_1d" )
	{
		check_ctfs(runner, 1, shapes, false, make_contiguous);
	}
	SECTION( "ctf_2d" )
	{
		check_ctfs(runner, 2, shapes, false, make_contiguous);
	}
}
