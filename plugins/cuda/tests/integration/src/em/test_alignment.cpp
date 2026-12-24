// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "slice_matching_tolerance.hpp"

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/differential_run.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/tolerance.hpp"
#include "../differential/value_domain.hpp"
#include "../test_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>
#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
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

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The two real types.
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

/// The triangle alone.
const std::vector<em::gridding_window> linear_window = { windows[1] };

const double minus_infinity = -std::numeric_limits<double>::infinity();

/// The size of a pixel of the cases, in angstroms.
const double pixel_size = 2.0;

em::ctf_optics make_optics()
{
	return em::ctf_optics(300.0, 2.7, 0.1);
}

/// A matching: the batches of its operands and its extents.
struct matching_shape
{
	/// The batch of the scores to add to, which is that of the scores.
	shape_type priors;
	shape_type images;
	shape_type volumes;
	shape_type transforms;
	shape_type shifts;
	/// The batch of the CTF parameters.
	shape_type transfers;
	shape_type radial;
	/// The extent n of the images.
	std::size_t slice_extent;
	/// The extent N of the volumes.
	std::size_t volume_extent;
};

/// Gives the value of an element of an input from its row-major index and
/// the value drawn for it.
using value_map = std::function<double(std::size_t index, double value)>;

/// How some inputs of a matching are mapped from the values drawn for
/// them.
struct matching_values
{
	value_map prior_map;
	value_map radial_map;
	/// The precision of the weights of the window.
	em::weight_precision precision = em::weight_precision::exact;
};

shape_type concatenate(const shape_type &batch, const shape_type &core)
{
	auto result = batch;
	result.insert(result.end(), core.begin(), core.end());
	return result;
}

/// Prepare a real input by mapping each element on the host.
cuda::input_preparation make_mapped(value_map map)
{
	return [map] (
		const const_array_ref &values,
		const execution_context &context
	)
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
			if (type == numerical_type::float32)
			{
				auto &value = static_cast<float*>(data)[i];
				value = static_cast<float>(map(i, static_cast<double>(value)));
			}
			else
			{
				auto &value = static_cast<double*>(data)[i];
				value = map(i, value);
			}
		}
		return result;
	};
}

/// CTF parameters: defoci from 5000 to 30000 angstroms, any angle and a
/// small phase shift.
double map_transfer(std::size_t index, double value)
{
	switch (index % 4)
	{
	case 0:
	case 1:
		return 17500.0 + 12500.0 * value;
	case 2:
		return 3.0 * value;
	default:
		return 0.2 * value;
	}
}

/// The case of a matching, held to the bound of its tolerance.
differential_case make_matching_case(
	numerical_type type,
	const matching_shape &shape,
	const em::gridding_window &window,
	const matching_values &values
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto N = shape.volume_extent;
	const auto n = shape.slice_extent;
	const auto optics = make_optics();

	differential_case result(
		std::make_shared<em::match_ctf_slices_likelihood_operation>(
			window,
			optics,
			pixel_size,
			values.precision
		),
		{
			operand_specification(shape.priors, type),
			operand_specification(
				concatenate(shape.images, { n, n / 2 + 1 }),
				complex_type
			),
			operand_specification(
				concatenate(shape.volumes, { N, N, N / 2 + 1 }),
				complex_type
			),
			operand_specification(
				concatenate(shape.transforms, { 3, 4 }),
				type
			),
			operand_specification(concatenate(shape.shifts, { 2 }), type),
			operand_specification(concatenate(shape.transfers, { 4 }), type),
			operand_specification(
				concatenate(shape.radial, { n / 2 + 1 }),
				type
			),
		},
		{
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			// Transforms that are not rotations and send some samples
			// beyond N / 2.
			value_domain(-1.5, 1.5),
			value_domain(-3.0, 3.0),
			value_domain(-1.0, 1.0),
			value_domain(0.25, 2.0),
		},
		{
			cuda::make_slice_matching_tolerance(
				window, optics, pixel_size, values.precision
			)
		}
	);
	result.set_preparation(5, make_mapped(&map_transfer));
	if (values.prior_map)
	{
		result.set_preparation(0, make_mapped(values.prior_map));
	}
	if (values.radial_map)
	{
		result.set_preparation(6, make_mapped(values.radial_map));
	}
	return result;
}

/// Check that every case of a maker agrees with the CPU, for both types and
/// every window, with the assignments a maker gives.
template <
	typename Shape,
	typename Values,
	typename MakeCase,
	typename MakeAssignments
>
void check_cases(
	const differential_run &runner,
	const std::vector<Shape> &shapes,
	const std::vector<em::gridding_window> &tried_windows,
	const Values &values,
	MakeCase make_case,
	MakeAssignments make_assignments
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
				const auto test = make_case(type, shape, window, values);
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

/// Check that every matching agrees with the CPU, for both types and
/// every window, with the assignments a maker gives.
template <typename MakeAssignments>
void check_matchings(
	const differential_run &runner,
	const std::vector<matching_shape> &shapes,
	const std::vector<em::gridding_window> &tried_windows,
	const matching_values &values,
	MakeAssignments make_assignments
)
{
	check_cases(
		runner,
		shapes,
		tried_windows,
		values,
		&make_matching_case,
		make_assignments
	);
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

/// I images that share V volumes at R orientations, under T shifts: a
/// score for each.
matching_shape make_shared(
	std::size_t images,
	std::size_t volumes,
	std::size_t orientations,
	std::size_t shifts,
	std::size_t slice_extent,
	std::size_t volume_extent
)
{
	return {
		{ images, volumes, orientations, shifts },
		{ images, 1, 1, 1 },
		{ volumes, 1, 1 },
		{ orientations, 1 },
		{ shifts },
		{ images, 1, 1, 1 },
		{},
		slice_extent,
		volume_extent
	};
}

/// P images with an orientation each, under T shifts: a score for each.
matching_shape make_paired(
	std::size_t pairs,
	std::size_t shifts,
	std::size_t slice_extent,
	std::size_t volume_extent
)
{
	return {
		{ pairs, shifts },
		{ pairs, 1 },
		{},
		{ pairs, 1 },
		{ shifts },
		{ pairs, 1 },
		{},
		slice_extent,
		volume_extent
	};
}

/// The same matching with other scores to add to.
matching_shape with_priors(matching_shape shape, shape_type priors)
{
	shape.priors = std::move(priors);
	return shape;
}

/// A correlation: the batches of its operands and its extents.
struct correlation_shape
{
	/// The batch of the accumulators, which is that of the outputs.
	shape_type accumulators;
	shape_type images;
	shape_type volumes;
	shape_type transforms;
	shape_type shifts;
	/// The batch of the CTF parameters.
	shape_type transfers;
	/// The batch of the weights of the hypotheses.
	shape_type weights;
	shape_type radial;
	/// The extent n of the images.
	std::size_t slice_extent;
	/// The extent N of the volumes.
	std::size_t volume_extent;
};

/// How some inputs of a correlation are mapped from the values drawn for
/// them.
struct correlation_values
{
	/// Maps both accumulators.
	value_map accumulator_map;
	value_map weight_map;
	value_map radial_map;
	/// The precision of the weights of the window.
	em::weight_precision precision = em::weight_precision::exact;
};

/// The case of a correlation, held to the bounds of its tolerances.
differential_case make_correlation_case(
	numerical_type type,
	const correlation_shape &shape,
	const em::gridding_window &window,
	const correlation_values &values
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto N = shape.volume_extent;
	const auto n = shape.slice_extent;
	const auto h = n / 2 + 1;
	const auto optics = make_optics();

	differential_case result(
		std::make_shared<em::correlate_ctf_slices_operation>(
			window,
			optics,
			pixel_size,
			values.precision
		),
		{
			operand_specification(
				concatenate(shape.accumulators, { h }),
				type
			),
			operand_specification(
				concatenate(shape.accumulators, { h }),
				type
			),
			operand_specification(
				concatenate(shape.images, { n, h }),
				complex_type
			),
			operand_specification(
				concatenate(shape.volumes, { N, N, N / 2 + 1 }),
				complex_type
			),
			operand_specification(
				concatenate(shape.transforms, { 3, 4 }),
				type
			),
			operand_specification(concatenate(shape.shifts, { 2 }), type),
			operand_specification(concatenate(shape.transfers, { 4 }), type),
			operand_specification(shape.weights, type),
			operand_specification(concatenate(shape.radial, { h }), type),
		},
		{
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			// Transforms that are not rotations and send some samples
			// beyond N / 2.
			value_domain(-1.5, 1.5),
			value_domain(-3.0, 3.0),
			value_domain(-1.0, 1.0),
			value_domain(-1.0, 1.0),
			value_domain(0.25, 2.0),
		},
		{
			cuda::make_slice_correlation_tolerance(
				0, window, optics, pixel_size, values.precision
			),
			cuda::make_slice_correlation_tolerance(
				1, window, optics, pixel_size, values.precision
			),
		}
	);
	result.set_preparation(6, make_mapped(&map_transfer));
	if (values.accumulator_map)
	{
		result.set_preparation(0, make_mapped(values.accumulator_map));
		result.set_preparation(1, make_mapped(values.accumulator_map));
	}
	if (values.weight_map)
	{
		result.set_preparation(7, make_mapped(values.weight_map));
	}
	if (values.radial_map)
	{
		result.set_preparation(8, make_mapped(values.radial_map));
	}
	return result;
}

/// Check that every correlation agrees with the CPU, for both types and
/// every window, with the assignments a maker gives.
template <typename MakeAssignments>
void check_correlations(
	const differential_run &runner,
	const std::vector<correlation_shape> &shapes,
	const std::vector<em::gridding_window> &tried_windows,
	const correlation_values &values,
	MakeAssignments make_assignments
)
{
	check_cases(
		runner,
		shapes,
		tried_windows,
		values,
		&make_correlation_case,
		make_assignments
	);
}

/// I images that share V volumes at R orientations, under T shifts, with a
/// weight each: the sums of each image.
correlation_shape make_shell_shared(
	std::size_t images,
	std::size_t volumes,
	std::size_t orientations,
	std::size_t shifts,
	std::size_t slice_extent,
	std::size_t volume_extent
)
{
	return {
		{ images, 1, 1, 1 },
		{ images, 1, 1, 1 },
		{ volumes, 1, 1 },
		{ orientations, 1 },
		{ shifts },
		{ images, 1, 1, 1 },
		{ images, volumes, orientations, shifts },
		{},
		slice_extent,
		volume_extent
	};
}

/// P images with an orientation each, under T shifts, with a weight each:
/// the sums of each image.
correlation_shape make_shell_paired(
	std::size_t pairs,
	std::size_t shifts,
	std::size_t slice_extent,
	std::size_t volume_extent
)
{
	return {
		{ pairs, 1 },
		{ pairs, 1 },
		{},
		{ pairs, 1 },
		{ shifts },
		{ pairs, 1 },
		{ pairs, shifts },
		{},
		slice_extent,
		volume_extent
	};
}

/// The same correlation with other accumulators.
correlation_shape with_accumulators(
	correlation_shape shape,
	shape_type accumulators
)
{
	shape.accumulators = std::move(accumulators);
	return shape;
}

/// The same correlation with other weights.
correlation_shape with_weights(correlation_shape shape, shape_type weights)
{
	shape.weights = std::move(weights);
	return shape;
}

/// The assignments of a case that place each output on its own
/// accumulator, as the operation allows, contiguous and strided.
std::vector<placement_assignment> make_own_in_place(
	const differential_case &test
)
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
		for (const auto &assignment : assignments)
		{
			const auto outputs = assignment.get_outputs();
			bool own = true;
			for (std::size_t output = 0; output < outputs.size(); ++output)
			{
				own = own && (
					!outputs[output].is_on_input() ||
					outputs[output].get_input() == output
				);
			}
			if (own)
			{
				result.push_back(assignment);
			}
		}
	}
	return result;
}

} // anonymous namespace

TEST_CASE(
	"match_ctf_slices_likelihood should agree with the CPU wherever its "
	"operands lie",
	"[cuda][em][alignment]"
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

	check_matchings(
		runner,
		{
			make_shared(2, 2, 3, 2, 8, 12),
			make_paired(3, 2, 7, 7),
		},
		{ windows[0], windows[3] },
		matching_values(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"match_ctf_slices_likelihood with coarse weights should agree with the CPU "
	"within what they allow",
	"[cuda][em][alignment]"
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

	// The linear window reads with the hardware's weights in single
	// precision; every other window, and double precision, weigh exactly,
	// within the exact bound. n = N reaches the voxel -N / 2 with mirrored
	// samples, which take the exact loop.
	matching_values values;
	values.precision = em::weight_precision::coarse;
	check_matchings(
		runner,
		{
			make_shared(2, 1, 5, 3, 32, 64),
			make_shared(2, 2, 5, 3, 33, 63),
			make_shared(2, 1, 5, 3, 32, 32),
			make_paired(3, 4, 16, 24),
			make_paired(3, 4, 7, 7),
		},
		windows,
		values,
		&make_contiguous
	);
}

TEST_CASE(
	"match_ctf_slices_likelihood should agree with the CPU on images and "
	"volumes of every parity",
	"[cuda][em][alignment]"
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

	SECTION( "images of 32 and 33" )
	{
		check_matchings(
			runner,
			{
				make_shared(2, 1, 4, 3, 32, 64),
				make_shared(2, 1, 4, 3, 33, 63),
				make_shared(2, 1, 4, 3, 32, 32),
				make_shared(2, 1, 4, 3, 33, 33),
			},
			windows,
			matching_values(),
			make_contiguous
		);
	}
	SECTION( "tiny volumes and images" )
	{
		check_matchings(
			runner,
			{
				make_shared(2, 1, 4, 3, 4, 1),
				make_shared(2, 1, 4, 3, 4, 2),
				make_shared(2, 1, 4, 3, 4, 3),
				make_shared(2, 1, 4, 3, 4, 4),
				make_shared(2, 1, 4, 3, 5, 5),
				make_shared(2, 1, 4, 3, 1, 4),
				make_shared(2, 1, 4, 3, 2, 5),
			},
			windows,
			matching_values(),
			make_contiguous
		);
	}
	SECTION( "a Kaiser-Bessel window of 8 voxels" )
	{
		check_matchings(
			runner,
			{
				make_shared(2, 1, 3, 2, 12, 24),
				make_shared(2, 1, 3, 2, 9, 9),
			},
			{ em::gridding_window::kaiser_bessel(4.0, 15.0) },
			matching_values(),
			make_contiguous
		);
	}
	SECTION( "slices of more than a part" )
	{
		// More than 1024 samples a slice, and more than 2048.
		check_matchings(
			runner,
			{
				make_shared(2, 1, 3, 2, 60, 60),
				make_paired(3, 2, 81, 96),
			},
			linear_window,
			matching_values(),
			make_contiguous
		);
	}
}

TEST_CASE(
	"match_ctf_slices_likelihood should agree with the CPU over batches of "
	"images, orientations and shifts",
	"[cuda][em][alignment]"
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
	const auto shared = make_shared(3, 2, 4, 5, 8, 12);
	const auto paired = make_paired(6, 5, 8, 12);

	SECTION( "scores that lack axes or hold them with an extent of one" )
	{
		check_matchings(
			runner,
			{
				// A score for all.
				with_priors(shared, {}),
				with_priors(paired, {}),
				// The orientations summed, and the volumes too.
				with_priors(shared, { 3, 2, 1, 5 }),
				with_priors(shared, { 3, 1, 1, 5 }),
				// The images and the shifts summed.
				with_priors(shared, { 1, 2, 4, 1 }),
				with_priors(shared, { 2, 4, 5 }),
				// Slices and rows summed: the images with the volumes, the
				// shifts with the orientations.
				with_priors(shared, { 1, 1, 4, 5 }),
				with_priors(shared, { 3, 2, 1, 1 }),
				with_priors(shared, { 1, 5 }),
				// The pairs summed, and the shifts.
				with_priors(paired, { 1, 5 }),
				with_priors(paired, { 6, 1 }),
			},
			{ windows[1], windows[3] },
			matching_values(),
			make_contiguous
		);
	}
	SECTION( "operands that step with others" )
	{
		check_matchings(
			runner,
			{
				// Shifts and radial weights of each image.
				{
					{ 3, 2, 4, 5 }, { 3, 1, 1, 1 }, { 2, 1, 1 }, { 4, 1 },
					{ 3, 1, 1, 5 }, { 3, 1, 1, 1 }, { 3, 1, 1, 1 }, 8, 12
				},
				// Shifts of each orientation, and CTF parameters of each.
				{
					{ 3, 4, 5 }, { 3, 1, 1 }, {}, { 4, 1 },
					{ 4, 5 }, { 4, 1 }, {}, 8, 12
				},
				// Classes of pairs: every image with its orientation, on
				// each volume.
				{
					{ 2, 6, 5 }, { 6, 1 }, { 2, 1, 1 }, { 6, 1 },
					{ 5 }, { 6, 1 }, { 6, 1 }, 8, 12
				},
				// Tilts of a particle: images with an orientation each
				// that share a shift, summed.
				{
					{ 3, 1, 5 }, { 3, 4, 1 }, {}, { 3, 4, 1 },
					{ 3, 1, 5 }, { 4, 1 }, {}, 8, 12
				},
				// A volume of each image.
				{
					{ 3, 4, 5 }, { 3, 1, 1 }, { 3, 1, 1 }, { 4, 1 },
					{ 5 }, { 3, 1, 1 }, {}, 8, 12
				},
				// One of everything.
				{ {}, {}, {}, {}, {}, {}, {}, 8, 12 },
			},
			{ windows[1], windows[3] },
			matching_values(),
			make_contiguous
		);
	}
	SECTION( "more rows and columns than a tile" )
	{
		check_matchings(
			runner,
			{
				// More shifts than the rows of any tile.
				make_shared(2, 1, 3, 200, 8, 8),
				// Row groups of several images, and lists of several
				// chunks.
				make_shared(21, 1, 300, 3, 8, 8),
				with_priors(make_shared(21, 1, 300, 3, 8, 8), { 1, 1, 300, 1 }),
				// A row of each tile, and more pairs than a block.
				make_paired(300, 1, 8, 8),
				make_paired(40, 40, 8, 8),
			},
			linear_window,
			matching_values(),
			make_contiguous
		);
	}
}

TEST_CASE(
	"match_ctf_slices_likelihood should leave at minus infinity the scores "
	"that are not scored",
	"[cuda][em][alignment]"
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
	// 5 images, 7 orientations and 3 shifts.
	const std::vector<matching_shape> shapes = {
		make_shared(5, 1, 7, 3, 8, 12),
		with_priors(make_shared(5, 1, 7, 3, 8, 12), { 5, 1, 7, 1 }),
		make_paired(35, 3, 8, 12),
	};
	const auto check = [&] (value_map map)
	{
		matching_values values;
		values.prior_map = std::move(map);
		check_matchings(
			runner,
			shapes,
			linear_window,
			values,
			make_contiguous
		);
	};

	SECTION( "some" )
	{
		check([] (std::size_t index, double value)
		{
			return index % 3 == 1 ? minus_infinity : value;
		});
	}
	SECTION( "most, so that images keep different orientations" )
	{
		check([] (std::size_t index, double value)
		{
			return index * 2654435761u % 11 < 9 ? minus_infinity : value;
		});
	}
	SECTION( "every one of an image" )
	{
		check([] (std::size_t index, double value)
		{
			return index < 42 ? minus_infinity : value;
		});
	}
	SECTION( "all" )
	{
		check([] (std::size_t, double) { return minus_infinity; });
	}
}

TEST_CASE(
	"match_ctf_slices_likelihood should agree with the CPU where radial "
	"weights are zero",
	"[cuda][em][alignment]"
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
	// 6 images of 12, so 7 shells, with radial weights of each image.
	auto shared = make_shared(6, 1, 5, 3, 12, 12);
	shared.radial = { 6, 1, 1, 1 };
	auto paired = make_paired(6, 3, 12, 12);
	paired.radial = { 6, 1 };
	const auto check = [&] (value_map map)
	{
		matching_values values;
		values.radial_map = std::move(map);
		check_matchings(
			runner,
			{ shared, with_priors(shared, { 1, 1, 5, 1 }), paired },
			{ windows[1], windows[3] },
			values,
			make_contiguous
		);
	};

	SECTION( "everywhere" )
	{
		check([] (std::size_t, double) { return 0.0; });
	}
	SECTION( "from a shell of each image on" )
	{
		// The image i reads up to the shell i: the first one the origin
		// alone and the last one every shell.
		check([] (std::size_t index, double value)
		{
			return index % 7 > index / 7 + 1 ? 0.0 : value;
		});
	}
	SECTION( "in shells below the last" )
	{
		check([] (std::size_t index, double value)
		{
			return index % 7 == 0 || index % 7 == 3 ? 0.0 : value;
		});
	}
	SECTION( "in every shell of some images" )
	{
		check([] (std::size_t index, double value)
		{
			return index / 7 % 2 == 0 ? 0.0 : value;
		});
	}
}

TEST_CASE(
	"match_ctf_slices_likelihood should agree with the CPU written over its "
	"scores to add to",
	"[cuda][em][alignment]"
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
	matching_values values;
	values.prior_map = [] (std::size_t index, double value)
	{
		return index % 4 == 2 ? minus_infinity : value;
	};

	check_matchings(
		runner,
		{
			make_shared(3, 2, 4, 5, 8, 12),
			with_priors(make_shared(3, 2, 4, 5, 8, 12), { 3, 1, 1, 5 }),
			with_priors(make_shared(3, 2, 4, 5, 8, 12), { 1, 2, 4, 1 }),
			make_paired(6, 5, 7, 7),
		},
		{ windows[0], windows[3] },
		values,
		in_place
	);
}

TEST_CASE(
	"match_ctf_slices_likelihood should give the scores to add to when it has "
	"no hypothesis",
	"[cuda][em][alignment]"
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

	check_matchings(
		runner,
		{
			// No orientation, which the scores sum.
			with_priors(make_shared(3, 2, 0, 5, 8, 12), { 3, 2, 1, 5 }),
			// No shift, which the scores sum.
			with_priors(make_paired(4, 0, 8, 12), { 4, 1 }),
			// No score.
			make_shared(3, 2, 0, 5, 8, 12),
			make_paired(0, 3, 8, 12),
		},
		{ windows[1] },
		matching_values(),
		make_contiguous
	);
}

TEST_CASE(
	"correlate_ctf_slices should agree with the CPU wherever its operands "
	"lie",
	"[cuda][em][alignment]"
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

	check_correlations(
		runner,
		{
			make_shell_shared(2, 2, 3, 2, 8, 12),
			make_shell_paired(3, 2, 7, 7),
		},
		{ windows[0], windows[3] },
		correlation_values(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"correlate_ctf_slices with coarse weights should agree with the CPU "
	"within what they allow",
	"[cuda][em][alignment]"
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

	correlation_values values;
	values.precision = em::weight_precision::coarse;
	check_correlations(
		runner,
		{
			make_shell_shared(2, 1, 5, 3, 32, 64),
			make_shell_shared(2, 1, 5, 3, 32, 32),
			make_shell_paired(3, 4, 16, 24),
			make_shell_paired(3, 4, 7, 7),
		},
		windows,
		values,
		&make_contiguous
	);
}

TEST_CASE(
	"correlate_ctf_slices should agree with the CPU on images and volumes "
	"of every parity",
	"[cuda][em][alignment]"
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

	SECTION( "images of 32 and 33, and tiny ones" )
	{
		check_correlations(
			runner,
			{
				make_shell_shared(2, 1, 4, 3, 32, 64),
				make_shell_shared(2, 1, 4, 3, 33, 63),
				make_shell_shared(2, 1, 4, 3, 33, 33),
				make_shell_shared(2, 1, 4, 3, 4, 1),
				make_shell_shared(2, 1, 4, 3, 5, 5),
				make_shell_shared(2, 1, 4, 3, 1, 4),
				make_shell_shared(2, 1, 4, 3, 2, 5),
			},
			windows,
			correlation_values(),
			make_contiguous
		);
	}
	SECTION( "slices of more than a part" )
	{
		check_correlations(
			runner,
			{
				make_shell_shared(2, 1, 3, 2, 60, 60),
				make_shell_paired(3, 2, 81, 96),
			},
			linear_window,
			correlation_values(),
			make_contiguous
		);
	}
}

TEST_CASE(
	"correlate_ctf_slices should agree with the CPU over batches of "
	"images, orientations and shifts",
	"[cuda][em][alignment]"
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
	const auto shared = make_shell_shared(3, 2, 4, 5, 8, 12);
	const auto paired = make_shell_paired(6, 5, 8, 12);

	SECTION( "accumulators that lack axes or hold them with an extent of one" )
	{
		check_correlations(
			runner,
			{
				// Sums for all.
				with_accumulators(shared, {}),
				with_accumulators(paired, {}),
				// Sums of each hypothesis.
				with_accumulators(shared, { 3, 2, 4, 5 }),
				with_accumulators(paired, { 6, 5 }),
				// Of each class, each orientation and each shift.
				with_accumulators(shared, { 2, 1, 1 }),
				with_accumulators(shared, { 1, 1, 4, 1 }),
				with_accumulators(shared, { 5 }),
				with_accumulators(paired, { 1, 5 }),
				// Of each image and shift, and of each image and class.
				with_accumulators(shared, { 3, 1, 1, 5 }),
				with_accumulators(shared, { 3, 2, 1, 1 }),
			},
			{ windows[1], windows[3] },
			correlation_values(),
			make_contiguous
		);
	}
	SECTION( "weights that broadcast" )
	{
		check_correlations(
			runner,
			{
				// One weight for all, one per image and one per shift.
				with_weights(shared, {}),
				with_weights(shared, { 3, 1, 1, 1 }),
				with_weights(shared, { 5 }),
				// One per orientation, summed by image.
				with_weights(shared, { 4, 1 }),
				with_weights(paired, { 6, 1 }),
			},
			{ windows[1] },
			correlation_values(),
			make_contiguous
		);
	}
	SECTION( "operands that step with others" )
	{
		check_correlations(
			runner,
			{
				// Shifts and radial weights of each image.
				{
					{ 3, 1, 1, 1 }, { 3, 1, 1, 1 }, { 2, 1, 1 }, { 4, 1 },
					{ 3, 1, 1, 5 }, { 3, 1, 1, 1 }, { 3, 2, 4, 5 },
					{ 3, 1, 1, 1 }, 8, 12
				},
				// Shifts of each orientation, and CTF parameters of each.
				{
					{ 3, 1, 1 }, { 3, 1, 1 }, {}, { 4, 1 },
					{ 4, 5 }, { 4, 1 }, { 3, 4, 5 }, {}, 8, 12
				},
				// Tilts of a particle: images with an orientation each
				// that share a shift, summed.
				{
					{ 3, 1, 1 }, { 3, 4, 1 }, {}, { 3, 4, 1 },
					{ 3, 1, 5 }, { 4, 1 }, { 3, 1, 5 }, {}, 8, 12
				},
				// One of everything.
				{ {}, {}, {}, {}, {}, {}, {}, {}, 8, 12 },
			},
			{ windows[1], windows[3] },
			correlation_values(),
			make_contiguous
		);
	}
	SECTION( "more units than a block" )
	{
		check_correlations(
			runner,
			{
				make_shell_shared(21, 1, 300, 3, 8, 8),
				with_accumulators(
					make_shell_shared(21, 1, 300, 3, 8, 8), { 1, 1, 300, 1 }
				),
				make_shell_paired(300, 1, 8, 8),
				with_accumulators(make_shell_paired(40, 40, 8, 8), { 40, 40 }),
			},
			linear_window,
			correlation_values(),
			make_contiguous
		);
	}
}

TEST_CASE(
	"correlate_ctf_slices should skip the hypotheses of weight 0",
	"[cuda][em][alignment]"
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
	// 5 images, 7 orientations and 3 shifts.
	const std::vector<correlation_shape> shapes = {
		make_shell_shared(5, 1, 7, 3, 8, 12),
		with_accumulators(make_shell_shared(5, 1, 7, 3, 8, 12), {}),
		with_accumulators(
			make_shell_shared(5, 1, 7, 3, 8, 12), { 5, 1, 7, 3 }
		),
		make_shell_paired(35, 3, 8, 12),
	};
	const auto check = [&] (value_map map, value_map accumulators)
	{
		correlation_values values;
		values.weight_map = std::move(map);
		values.accumulator_map = std::move(accumulators);
		check_correlations(
			runner,
			shapes,
			linear_window,
			values,
			make_contiguous
		);
	};

	SECTION( "some" )
	{
		check(
			[] (std::size_t index, double value)
			{
				return index % 3 == 1 ? 0.0 : value;
			},
			nullptr
		);
	}
	SECTION( "most, so that images keep different orientations" )
	{
		check(
			[] (std::size_t index, double value)
			{
				return index * 2654435761u % 11 < 9 ? 0.0 : value;
			},
			nullptr
		);
	}
	SECTION( "every one of an image" )
	{
		check(
			[] (std::size_t index, double value)
			{
				return index < 21 ? 0.0 : value;
			},
			nullptr
		);
	}
	SECTION( "all, with accumulators of -0 that become +0" )
	{
		check(
			[] (std::size_t, double) { return 0.0; },
			[] (std::size_t, double) { return -0.0; }
		);
	}
	SECTION( "most, among the orientations of an image past a block" )
	{
		// 600 orientations, whose live ones each image lists in order.
		correlation_values values;
		values.weight_map = [] (std::size_t index, double value)
		{
			return index * 2654435761u % 11 < 9 ? 0.0 : value;
		};
		check_correlations(
			runner,
			{
				make_shell_shared(3, 1, 600, 2, 8, 8),
				with_accumulators(make_shell_shared(3, 1, 600, 2, 8, 8), {}),
			},
			linear_window,
			values,
			make_contiguous
		);
	}
}

TEST_CASE(
	"correlate_ctf_slices should agree with the CPU where radial weights "
	"are zero",
	"[cuda][em][alignment]"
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
	// 6 images of 12, so 7 shells, with radial weights of each image.
	auto shared = make_shell_shared(6, 1, 5, 3, 12, 12);
	shared.radial = { 6, 1, 1, 1 };
	auto paired = make_shell_paired(6, 3, 12, 12);
	paired.radial = { 6, 1 };
	const auto check = [&] (value_map map)
	{
		correlation_values values;
		values.radial_map = std::move(map);
		check_correlations(
			runner,
			{ shared, with_accumulators(shared, { 1, 1, 5, 1 }), paired },
			{ windows[1], windows[3] },
			values,
			make_contiguous
		);
	};

	SECTION( "everywhere" )
	{
		check([] (std::size_t, double) { return 0.0; });
	}
	SECTION( "from a shell of each image on" )
	{
		// The image i reads up to the shell i: the first one the origin
		// alone and the last one every shell.
		check([] (std::size_t index, double value)
		{
			return index % 7 > index / 7 + 1 ? 0.0 : value;
		});
	}
	SECTION( "in shells below the last" )
	{
		check([] (std::size_t index, double value)
		{
			return index % 7 == 0 || index % 7 == 3 ? 0.0 : value;
		});
	}
}

TEST_CASE(
	"correlate_ctf_slices should agree with the CPU written over its "
	"accumulators",
	"[cuda][em][alignment]"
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
	correlation_values values;
	values.weight_map = [] (std::size_t index, double value)
	{
		return index % 4 == 2 ? 0.0 : value;
	};

	check_correlations(
		runner,
		{
			make_shell_shared(3, 2, 4, 5, 8, 12),
			with_accumulators(make_shell_shared(3, 2, 4, 5, 8, 12), { 5 }),
			with_accumulators(
				make_shell_shared(3, 2, 4, 5, 8, 12), { 3, 2, 4, 5 }
			),
			make_shell_paired(6, 5, 7, 7),
		},
		{ windows[0], windows[3] },
		values,
		&make_own_in_place
	);
}

TEST_CASE(
	"correlate_ctf_slices should give the accumulators when it has no "
	"hypothesis",
	"[cuda][em][alignment]"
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

	check_correlations(
		runner,
		{
			// No orientation, which the sums of an image add up.
			make_shell_shared(3, 2, 0, 5, 8, 12),
			// No shift.
			make_shell_paired(4, 0, 8, 12),
			// No sum.
			make_shell_paired(0, 3, 8, 12),
		},
		{ windows[1] },
		correlation_values(),
		make_contiguous
	);
}
