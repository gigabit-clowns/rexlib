// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "slice_insertion_tolerance.hpp"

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
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/reconstruction/insert_ctf_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_slices_operation.hpp>
#include <rexlib/em/ops/reconstruction/insert_weighted_slices_operation.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <random>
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

/// An insertion: the batches of its operands and its extents.
struct insertion_shape
{
	/// The batch of both accumulators.
	shape_type accumulators;
	/// The batch of the slices.
	shape_type slices;
	/// The batch of the transforms.
	shape_type transforms;
	/// The batch of the shifts and of their weights.
	shape_type shifts;
	/// The batch of the radial weights.
	shape_type radial;
	/// The extent n of the slices.
	std::size_t slice_extent;
	/// The extent N of the volumes.
	std::size_t volume_extent;
	/// The batch of the weights of the frequencies or of the CTF
	/// parameters, when has_extra; that of the slices otherwise.
	shape_type extra = {};
	bool has_extra = false;
};

/// A shape whose weights of the frequencies or CTF parameters have their
/// own batch.
insertion_shape with_extra(insertion_shape shape, shape_type batch)
{
	shape.extra = std::move(batch);
	shape.has_extra = true;
	return shape;
}

/// Gives the value of an element of an input from its row-major index and
/// the value drawn for it.
using value_map = std::function<double(std::size_t index, double value)>;

/// The values of an insertion's inputs, and how some of them are mapped.
struct insertion_values
{
	value_domain accumulators = value_domain(-1.0, 1.0);
	value_domain slices = value_domain(-1.0, 1.0);
	/// Transforms that are not rotations and send some samples beyond
	/// N / 2.
	value_domain transforms = value_domain(-1.5, 1.5);
	value_domain shifts = value_domain(-3.0, 3.0);
	value_domain weights = value_domain(-1.0, 1.0);
	value_domain radial = value_domain(0.25, 2.0);
	value_map transform_map;
	value_map weight_map;
	value_map radial_map;
	/// The insertion, and how it weighs its samples.
	cuda::slice_insertion_weighting weighting =
		cuda::slice_insertion_weighting::unit();
	/// The weights of the frequencies, or the CTF parameters.
	value_domain extra = value_domain(-1.0, 1.0);
	value_map extra_map;
};

/// The values of insert_weighted_slices: weights of the frequencies in
/// [-1, 1].
insertion_values make_spectrum_values()
{
	insertion_values result;
	result.weighting = cuda::slice_insertion_weighting::spectrum();
	return result;
}

/// The values of insert_ctf_slices: defoci from 5000 to 30000 angstroms,
/// any angle and a small phase shift, under realistic optics. Without
/// amplitude contrast and phase shift, c(0) is 0.
insertion_values make_ctf_values(bool zero_at_origin = false)
{
	insertion_values result;
	result.weighting = cuda::slice_insertion_weighting::ctf(
		em::ctf_optics(300.0, 2.7, zero_at_origin ? 0.0 : 0.1),
		2.0
	);
	result.extra_map = [zero_at_origin] (std::size_t index, double value)
	{
		switch (index % 4)
		{
		case 0:
		case 1:
			return 17500.0 + 12500.0 * value;
		case 2:
			return 3.0 * value;
		default:
			return zero_at_origin ? 0.0 : 0.2 * value;
		}
	};
	return result;
}

/// The values of each sibling of insert_slices.
std::vector<insertion_values> make_sibling_values()
{
	return { make_spectrum_values(), make_ctf_values() };
}

/// The name of the insertion of some values.
const char* get_insertion_name(const insertion_values &values)
{
	switch (values.weighting.get_kind())
	{
	case cuda::slice_insertion_weighting::kind::spectrum:
		return "insert_weighted_slices";
	case cuda::slice_insertion_weighting::kind::ctf:
		return "insert_ctf_slices";
	case cuda::slice_insertion_weighting::kind::unit:
	default:
		return "insert_slices";
	}
}

/// The operation of a weighting.
std::shared_ptr<const operation> make_insertion_operation(
	const cuda::slice_insertion_weighting &weighting,
	const em::gridding_window &window
)
{
	switch (weighting.get_kind())
	{
	case cuda::slice_insertion_weighting::kind::spectrum:
		return std::make_shared<em::insert_weighted_slices_operation>(window);
	case cuda::slice_insertion_weighting::kind::ctf:
		return std::make_shared<em::insert_ctf_slices_operation>(
			window,
			*weighting.get_optics(),
			weighting.get_pixel_size()
		);
	case cuda::slice_insertion_weighting::kind::unit:
	default:
		return std::make_shared<em::insert_slices_operation>(window);
	}
}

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

/// The case of an insertion, held to the bound of its tolerance or, when
/// @p exact, to the bits.
differential_case make_insertion_case(
	numerical_type type,
	const insertion_shape &shape,
	const em::gridding_window &window,
	const insertion_values &values,
	bool exact = false
)
{
	const auto complex_type = type == numerical_type::float32
		? numerical_type::complex_float32
		: numerical_type::complex_float64;
	const auto N = shape.volume_extent;
	const auto n = shape.slice_extent;
	const shape_type volume = { N, N, N / 2 + 1 };
	const auto &weighting = values.weighting;
	using kind = cuda::slice_insertion_weighting::kind;

	// insert_slices' inputs, then the weights of the frequencies or the
	// CTF parameters at their place.
	std::vector<operand_specification> specifications = {
		operand_specification(
			concatenate(shape.accumulators, volume),
			complex_type
		),
		operand_specification(concatenate(shape.accumulators, volume), type),
		operand_specification(
			concatenate(shape.slices, { n, n / 2 + 1 }),
			complex_type
		),
		operand_specification(concatenate(shape.transforms, { 3, 4 }), type),
		operand_specification(concatenate(shape.shifts, { 2 }), type),
		operand_specification(shape.shifts, type),
		operand_specification(
			concatenate(shape.radial, { n / 2 + 1 }),
			type
		),
	};
	std::vector<value_domain> domains = {
		values.accumulators,
		values.accumulators,
		values.slices,
		values.transforms,
		values.shifts,
		values.weights,
		values.radial,
	};
	const auto &extra_batch = shape.has_extra ? shape.extra : shape.slices;
	std::size_t extra_index = 0;
	if (weighting.get_kind() == kind::spectrum)
	{
		extra_index = 3;
		specifications.insert(
			specifications.begin() + 3,
			operand_specification(
				concatenate(extra_batch, { n, n / 2 + 1 }),
				type
			)
		);
		domains.insert(domains.begin() + 3, values.extra);
	}
	else if (weighting.get_kind() == kind::ctf)
	{
		extra_index = 5;
		specifications.insert(
			specifications.begin() + 5,
			operand_specification(concatenate(extra_batch, { 4 }), type)
		);
		domains.insert(domains.begin() + 5, values.extra);
	}

	differential_case result(
		make_insertion_operation(weighting, window),
		std::move(specifications),
		std::move(domains),
		exact
			? std::vector<cuda::tolerance>(2)
			: std::vector<cuda::tolerance>{
				cuda::make_slice_insertion_tolerance(window, 0, weighting),
				cuda::make_slice_insertion_tolerance(window, 1, weighting),
			}
	);
	if (values.transform_map)
	{
		result.set_preparation(
			weighting.get_transform_index(),
			make_mapped(values.transform_map)
		);
	}
	if (values.weight_map)
	{
		result.set_preparation(
			weighting.get_weight_index(),
			make_mapped(values.weight_map)
		);
	}
	if (values.radial_map)
	{
		result.set_preparation(
			weighting.get_radial_index(),
			make_mapped(values.radial_map)
		);
	}
	if (values.extra_map && extra_index != 0)
	{
		result.set_preparation(extra_index, make_mapped(values.extra_map));
	}
	return result;
}

/// Check that every insertion agrees with the CPU, for both types and
/// every window, with the assignments a maker gives.
template <typename MakeAssignments>
void check_insertions(
	const differential_run &runner,
	const std::vector<insertion_shape> &shapes,
	const std::vector<em::gridding_window> &tried_windows,
	const insertion_values &values,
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
				INFO( get_insertion_name(values) );
				const auto test =
					make_insertion_case(type, shape, window, values);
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

/// Transforms whose first two rows are a fixed matrix, with a translation
/// as drawn.
value_map make_frame(std::vector<double> rows)
{
	return [rows] (std::size_t index, double value)
	{
		const auto element = index % 12;
		const auto row = element / 4;
		const auto column = element % 4;
		if (column == 3 || row == 2)
		{
			return value;
		}
		return rows[row * 3 + column];
	};
}

/// An array in host memory of a context, its values drawn from [-1, 1], or
/// given by a map of their index when there is one.
array make_drawn(
	const shape_type &extents,
	numerical_type type,
	const execution_context &context,
	std::mt19937 &generator,
	const value_map &map = value_map()
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	std::size_t count = get_category(type) == numerical_type_category::complex
		? 2
		: 1;
	for (const auto extent : extents)
	{
		count *= extent;
	}
	std::uniform_real_distribution<double> draw(-1.0, 1.0);
	const auto is_single = type == numerical_type::float32 ||
		type == numerical_type::complex_float32;
	auto *data = get_host_data(array_ref(result));
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto value = map ? map(i, draw(generator)) : draw(generator);
		if (is_single)
		{
			static_cast<float*>(data)[i] = static_cast<float>(value);
		}
		else
		{
			static_cast<double*>(data)[i] = value;
		}
	}
	return result;
}

/// The bytes of an array, copied to the host.
std::vector<unsigned char> read_bytes(
	const const_array_ref &values,
	const execution_context &context
)
{
	const auto host =
		transfer_copy(values, memory_resource_affinity::host, context);
	const auto &descriptor = host.get_descriptor();
	shape_type extents;
	descriptor.get_layout().get_extents(extents);
	std::size_t size = get_size(descriptor.get_data_type());
	for (const auto extent : extents)
	{
		size *= extent;
	}
	std::vector<unsigned char> result(size);
	std::memcpy(result.data(), get_host_data(const_array_ref(host)), size);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"insert_slices should agree with the CPU wherever its operands lie",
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

	check_insertions(
		runner,
		{
			{ {}, { 3 }, { 3 }, { 3 }, {}, 8, 16 },
			{ { 2, 1 }, { 2, 3 }, { 2, 3 }, {}, { 3 }, 7, 9 },
		},
		{ windows[0], windows[3] },
		insertion_values(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"insert_slices should agree with the CPU on slices and volumes of every "
	"parity",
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

	SECTION( "slices of 32 and 33" )
	{
		check_insertions(
			runner,
			{
				{ {}, { 4 }, { 4 }, {}, {}, 32, 64 },
				{ {}, { 4 }, { 4 }, {}, {}, 33, 63 },
				{ {}, { 4 }, { 4 }, {}, {}, 32, 32 },
				{ {}, { 4 }, { 4 }, {}, {}, 33, 33 },
			},
			windows,
			insertion_values(),
			make_contiguous
		);
	}
	SECTION( "tiny volumes and slices" )
	{
		check_insertions(
			runner,
			{
				{ {}, { 8 }, { 8 }, {}, {}, 4, 1 },
				{ {}, { 8 }, { 8 }, {}, {}, 4, 2 },
				{ {}, { 8 }, { 8 }, {}, {}, 4, 3 },
				{ {}, { 8 }, { 8 }, {}, {}, 4, 4 },
				{ {}, { 8 }, { 8 }, {}, {}, 5, 5 },
				{ {}, { 8 }, { 8 }, {}, {}, 1, 4 },
				{ {}, { 8 }, { 8 }, {}, {}, 2, 5 },
			},
			windows,
			insertion_values(),
			make_contiguous
		);
	}
	SECTION( "a Kaiser-Bessel window of 8 voxels" )
	{
		check_insertions(
			runner,
			{
				{ {}, { 3 }, { 3 }, {}, {}, 12, 24 },
				{ {}, { 3 }, { 3 }, {}, {}, 9, 9 },
			},
			{ em::gridding_window::kaiser_bessel(4.0, 15.0) },
			insertion_values(),
			make_contiguous
		);
	}
}

TEST_CASE(
	"insert_slices should agree with the CPU over batches of slices, images "
	"and shifts",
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

	check_insertions(
		runner,
		{
			// I images at R transforms under T shifts.
			{ {}, { 2, 1, 1 }, { 3, 1 }, { 2, 3, 2 }, {}, 8, 16 },
			// Two volumes, and slices of each.
			{ { 2, 1 }, { 2, 5 }, { 2, 5 }, { 2, 5 }, { 2, 1 }, 9, 9 },
			// Two volumes that every slice is inserted into.
			{ { 2, 1 }, { 1, 4 }, { 1, 4 }, {}, {}, 8, 8 },
			// Many slices, each of its own radial weights.
			{ {}, { 300 }, { 300 }, { 300 }, { 300 }, 8, 12 },
			// Many volumes.
			{ { 70 }, { 70 }, { 70 }, {}, {}, 4, 4 },
		},
		{ windows[1], windows[3] },
		insertion_values(),
		make_contiguous
	);
}

TEST_CASE(
	"insert_slices should agree with the CPU written over its accumulators",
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

	check_insertions(
		runner,
		{
			{ {}, { 3 }, { 3 }, {}, {}, 8, 16 },
			{ { 2, 1 }, { 2, 3 }, { 2, 3 }, {}, {}, 7, 7 },
			{ {}, { 0 }, { 0 }, {}, {}, 8, 8 },
		},
		{ windows[0], windows[3] },
		insertion_values(),
		in_place
	);
}

TEST_CASE(
	"insert_slices should copy the accumulators when it inserts nothing",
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

	SECTION( "an empty batch" )
	{
		check_insertions(
			runner,
			{
				{ {}, { 0 }, { 0 }, {}, {}, 8, 8 },
				{ { 2, 1 }, { 2, 0 }, { 2, 0 }, {}, {}, 8, 9 },
				{ { 0 }, { 0 }, { 0 }, {}, {}, 8, 8 },
				{ { 3, 1 }, { 1, 0 }, {}, {}, {}, 4, 4 },
			},
			{ windows[0] },
			insertion_values(),
			make_contiguous
		);
	}
	SECTION( "weights of 0" )
	{
		auto values = insertion_values();
		values.weight_map = [] (std::size_t, double) { return 0.0; };
		check_insertions(
			runner,
			{ { {}, { 3 }, { 3 }, { 3 }, {}, 8, 8 } },
			{ windows[0], windows[3] },
			values,
			make_contiguous
		);
	}
}

TEST_CASE(
	"insert_slices should agree with the CPU on notable values",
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
	const std::vector<insertion_shape> shapes = {
		{ {}, { 4, 1 }, { 4, 1 }, { 4, 2 }, { 4, 1 }, 8, 16 },
		{ {}, { 4, 1 }, { 4, 1 }, { 4, 2 }, { 4, 1 }, 7, 7 },
	};

	SECTION( "notable slices and accumulators" )
	{
		auto values = insertion_values();
		values.slices = value_domain::make_notable();
		values.accumulators = value_domain::make_notable();
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
	SECTION( "notable slices under weights of 0 and radial weights of 0" )
	{
		auto values = insertion_values();
		values.slices = value_domain::make_notable();
		values.weight_map = [] (std::size_t index, double value)
		{
			return index % 3 == 0 ? 0.0 : value;
		};
		values.radial_map = [] (std::size_t index, double value)
		{
			return index % 2 == 0 ? 0.0 : value;
		};
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
	SECTION( "shift weights that cancel" )
	{
		auto values = insertion_values();
		values.weight_map = [] (std::size_t index, double)
		{
			return index % 2 == 0 ? 1.0 : -1.0;
		};
		values.shifts = value_domain::make_whole_numbers(0, 0);
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
}

TEST_CASE(
	"insert_slices should agree with the CPU on frames of every kind",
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
	const std::vector<insertion_shape> shapes = {
		{ {}, { 3 }, { 3 }, {}, {}, 8, 16 },
		{ {}, { 3 }, { 3 }, {}, {}, 9, 9 },
		{ {}, { 3 }, { 3 }, {}, {}, 8, 8 },
	};
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	const std::vector<std::vector<double>> frames = {
		// The identity, and rotations by 90 degrees about z and about x.
		{ 1, 0, 0, 0, 1, 0 },
		{ 0, -1, 0, 1, 0, 0 },
		{ 1, 0, 0, 0, 0, 1 },
		// A tilt about one axis.
		{ 0.6, 0, 0.8, 0, 1, 0 },
		// Scaled up and down, and singular.
		{ 3, 0, 0, 0, 2.5, 0 },
		{ 0.25, 0.1, 0, 0, 0.3, 0 },
		{ 1, 1, 0, 1, 1, 0 },
		{ 0, 0, 0, 0, 0, 0 },
		// Not finite.
		{ nan, 0, 0, 0, 1, 0 },
		{ 1, 0, 0, 0, std::numeric_limits<double>::infinity(), 0 },
	};
	for (const auto &frame : frames)
	{
		auto values = insertion_values();
		values.transforms = value_domain(-2.0, 2.0);
		values.transform_map = make_frame(frame);
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
}

TEST_CASE(
	"insert_slices should give the same bits on every launch",
	"[cuda][em][reconstruction]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}
	// The device against itself, exactly.
	const differential_run runner(fixture.get_context(), fixture.get_context());

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : real_types)
	{
		for (const auto &window : windows)
		{
			const auto test = make_insertion_case(
				type,
				{
					{ 2, 1, 1 }, { 2, 64, 1 }, { 2, 64, 1 }, { 2, 64, 2 }, {},
					16, 17
				},
				window,
				insertion_values(),
				true
			);
			const auto assignments = make_contiguous(test);
			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed++
			);
		}
	}
	CHECK( compared > 0 );
}

TEST_CASE(
	"insert_slices should give the same bits in one call as in two calls of "
	"the halves of its slices",
	"[cuda][em][reconstruction]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}
	const auto &context = fixture.get_context();
	const std::size_t n = 12;
	const std::size_t N = 15;
	const std::size_t half = 20;
	const shape_type volume = { 2, 1, N, N, N / 2 + 1 };

	for (const auto type : real_types)
	{
		for (const auto &window : windows)
		{
			const auto complex_type = type == numerical_type::float32
				? numerical_type::complex_float32
				: numerical_type::complex_float64;
			std::mt19937 generator(7);
			const auto numerator =
				make_drawn(volume, complex_type, context, generator);
			const auto denominator =
				make_drawn(volume, type, context, generator);
			const auto radial = make_drawn(
				{ n / 2 + 1 }, type, context, generator,
				[] (std::size_t, double value) { return 1.5 + value; }
			);
			// Each half its own slices, transforms, shifts and weights;
			// the whole holds both, the first half first.
			std::vector<array> halves[2];
			for (auto &operands : halves)
			{
				operands.push_back(make_drawn(
					{ 2, half, n, n / 2 + 1 }, complex_type, context, generator
				));
				operands.push_back(make_drawn(
					{ 2, half, 3, 4 }, type, context, generator
				));
				operands.push_back(make_drawn(
					{ 2, half, 2 }, type, context, generator
				));
				operands.push_back(make_drawn(
					{ 2, half }, type, context, generator
				));
			}
			const shape_type whole_extents[4] = {
				{ 2, 2 * half, n, n / 2 + 1 },
				{ 2, 2 * half, 3, 4 },
				{ 2, 2 * half, 2 },
				{ 2, 2 * half },
			};
			std::vector<array> whole;
			for (std::size_t operand = 0; operand < 4; ++operand)
			{
				const auto operand_type = operand == 0 ? complex_type : type;
				auto joined = make_drawn(
					whole_extents[operand], operand_type, context, generator
				);
				// Each accumulator's slices: the first half, then the
				// second.
				const auto bytes = read_bytes(halves[0][operand], context);
				const auto other = read_bytes(halves[1][operand], context);
				const auto row = bytes.size() / 2;
				auto *data = static_cast<unsigned char*>(
					get_host_data(array_ref(joined))
				);
				for (std::size_t pair = 0; pair < 2; ++pair)
				{
					std::memcpy(
						data + pair * 2 * row,
						bytes.data() + pair * row,
						row
					);
					std::memcpy(
						data + pair * 2 * row + row,
						other.data() + pair * row,
						row
					);
				}
				whole.push_back(std::move(joined));
			}
			const auto insert = [&] (
				const const_array_ref &numerators,
				const const_array_ref &denominators,
				const std::vector<array> &operands
			)
			{
				return em::insert_slices(
					numerators,
					denominators,
					operands[0],
					operands[1],
					operands[2],
					operands[3],
					radial,
					window,
					context
				);
			};

			const auto once = insert(numerator, denominator, whole);
			const auto first = insert(numerator, denominator, halves[0]);
			const auto twice = insert(first.first, first.second, halves[1]);
			INFO( to_string(type) );
			CHECK(
				read_bytes(once.first, context) ==
				read_bytes(twice.first, context)
			);
			CHECK(
				read_bytes(once.second, context) ==
				read_bytes(twice.second, context)
			);
		}
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should agree with the CPU "
	"wherever their operands lie",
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

	for (const auto &values : make_sibling_values())
	{
		check_insertions(
			runner,
			{
				{ {}, { 3 }, { 3 }, { 3 }, {}, 8, 16 },
				with_extra(
					{ { 2, 1 }, { 2, 3 }, { 2, 3 }, {}, { 3 }, 7, 9 },
					{ 3 }
				),
			},
			{ windows[0], windows[3] },
			values,
			[] (const differential_case &test)
			{
				return cuda::make_layout_sweep(
					test,
					make_span(device_memories)
				);
			}
		);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should agree with the CPU "
	"on slices and volumes of every parity",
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

	for (const auto &values : make_sibling_values())
	{
		check_insertions(
			runner,
			{
				{ {}, { 4 }, { 4 }, {}, {}, 32, 64 },
				{ {}, { 4 }, { 4 }, {}, {}, 33, 63 },
				{ {}, { 4 }, { 4 }, {}, {}, 33, 33 },
				{ {}, { 8 }, { 8 }, {}, {}, 4, 1 },
				{ {}, { 8 }, { 8 }, {}, {}, 5, 5 },
				{ {}, { 8 }, { 8 }, {}, {}, 1, 4 },
				{ {}, { 8 }, { 8 }, {}, {}, 2, 5 },
			},
			windows,
			values,
			make_contiguous
		);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should agree with the CPU "
	"over batches of slices, images and shifts",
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

	for (const auto &values : make_sibling_values())
	{
		check_insertions(
			runner,
			{
				// I images at R transforms under T shifts, each image its
				// own weights; then one for all.
				{ {}, { 2, 1, 1 }, { 3, 1 }, { 2, 3, 2 }, {}, 8, 16 },
				with_extra(
					{ {}, { 2, 1, 1 }, { 3, 1 }, { 2, 3, 2 }, {}, 8, 16 },
					{}
				),
				// Each pair of image and transform its own weights.
				with_extra(
					{ {}, { 2, 1, 1 }, { 3, 1 }, { 2, 3, 2 }, {}, 9, 9 },
					{ 2, 3, 1 }
				),
				// Two volumes, and slices of each.
				{ { 2, 1 }, { 2, 5 }, { 2, 5 }, { 2, 5 }, { 2, 1 }, 9, 9 },
				// Many slices.
				{ {}, { 300 }, { 300 }, { 300 }, { 300 }, 8, 12 },
				// Many volumes.
				{ { 70 }, { 70 }, { 70 }, {}, {}, 4, 4 },
			},
			{ windows[1], windows[3] },
			values,
			make_contiguous
		);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should agree with the CPU "
	"written over their accumulators",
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
		return cuda::make_in_place_assignments(
			test,
			operand_placement(
				operand_placement::layout::strided,
				placement_memory::device
			)
		);
	};

	for (const auto &values : make_sibling_values())
	{
		check_insertions(
			runner,
			{
				{ {}, { 3 }, { 3 }, {}, {}, 8, 16 },
				{ { 2, 1 }, { 2, 3 }, { 2, 3 }, {}, {}, 7, 7 },
			},
			{ windows[0], windows[3] },
			values,
			in_place
		);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should copy the "
	"accumulators when they insert nothing",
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

	for (auto values : make_sibling_values())
	{
		check_insertions(
			runner,
			{
				{ {}, { 0 }, { 0 }, {}, {}, 8, 8 },
				{ { 2, 1 }, { 2, 0 }, { 2, 0 }, {}, {}, 8, 9 },
			},
			{ windows[0] },
			values,
			make_contiguous
		);
		values.weight_map = [] (std::size_t, double) { return 0.0; };
		check_insertions(
			runner,
			{ { {}, { 3 }, { 3 }, { 3 }, {}, 8, 8 } },
			{ windows[0], windows[3] },
			values,
			make_contiguous
		);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should agree with the CPU "
	"on notable values",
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
	const std::vector<insertion_shape> shapes = {
		{ {}, { 4, 1 }, { 4, 1 }, { 4, 2 }, { 4, 1 }, 8, 16 },
		{ {}, { 4, 1 }, { 4, 1 }, { 4, 2 }, { 4, 1 }, 7, 7 },
	};

	SECTION( "notable slices and accumulators" )
	{
		for (auto values : make_sibling_values())
		{
			values.slices = value_domain::make_notable();
			values.accumulators = value_domain::make_notable();
			check_insertions(runner, shapes, windows, values, make_contiguous);
		}
	}
	SECTION( "notable weights of the frequencies" )
	{
		auto values = make_spectrum_values();
		values.extra = value_domain::make_notable();
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
	SECTION( "weights of the frequencies of 0" )
	{
		auto values = make_spectrum_values();
		values.slices = value_domain::make_notable();
		values.extra_map = [] (std::size_t index, double value)
		{
			return index % 2 == 0 ? 0.0 : value;
		};
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
	SECTION( "notable CTF parameters" )
	{
		auto values = make_ctf_values();
		values.extra = value_domain::make_notable();
		values.extra_map = value_map();
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
	SECTION( "notable slices under a CTF that is 0 at the origin" )
	{
		auto values = make_ctf_values(true);
		values.slices = value_domain::make_notable();
		check_insertions(runner, shapes, windows, values, make_contiguous);
	}
}

TEST_CASE(
	"insert_weighted_slices and insert_ctf_slices should give the same bits "
	"on every launch",
	"[cuda][em][reconstruction]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}
	// The device against itself, exactly.
	const differential_run runner(fixture.get_context(), fixture.get_context());

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto &values : make_sibling_values())
	{
		for (const auto type : real_types)
		{
			for (const auto &window : { windows[1], windows[3] })
			{
				INFO( get_insertion_name(values) );
				const auto test = make_insertion_case(
					type,
					{
						{ 2, 1, 1 }, { 2, 64, 1 }, { 2, 64, 1 }, { 2, 64, 2 },
						{}, 16, 17
					},
					window,
					values,
					true
				);
				const auto assignments = make_contiguous(test);
				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed++
				);
			}
		}
	}
	CHECK( compared > 0 );
}
