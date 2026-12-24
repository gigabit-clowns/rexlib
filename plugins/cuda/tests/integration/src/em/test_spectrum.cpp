// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "../differential/check_agreement.hpp"
#include "../differential/differential_case.hpp"
#include "../differential/differential_run.hpp"
#include "../differential/operand_placement.hpp"
#include "../differential/placement_assignment.hpp"
#include "../differential/placement_sweep.hpp"
#include "../differential/value_domain.hpp"
#include "../test_fixture.hpp"
#include "spectrum_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_average_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_3d_operation.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>
#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>

#include <cmath>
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

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// The two types of a shift, with the complex type of their spectra.
const std::vector<std::pair<numerical_type, numerical_type>> shift_types = {
	{ numerical_type::float32, numerical_type::complex_float32 },
	{ numerical_type::float64, numerical_type::complex_float64 },
};

/// The types of a spectrum.
const std::vector<numerical_type> spectrum_types = {
	numerical_type::complex_float16,
	numerical_type::complex_float32,
	numerical_type::complex_float64,
};

/// How the shifts are drawn: the range of their values, in units of the
/// extent n of the images, and whether they are whole.
struct shift_range
{
	double low;
	double high;
	bool is_whole;
};

/// Shifts of a fraction of a pixel up to twice the image, whole shifts,
/// and shifts so large that k s / n reaches 10^6 turns.
const std::vector<shift_range> shift_ranges = {
	{ -2.0, 2.0, false },
	{ -1.0, 1.0, true },
	{ -1.0e4, 1.0e4, false },
};

/// Map the values drawn from [0, 1] for the shifts onto a range of n, on
/// the host.
cuda::input_preparation make_shift_preparation(
	shift_range range,
	std::size_t extent
)
{
	return [range, extent]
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
		for (const auto extent_of_axis : extents)
		{
			count *= extent_of_axis;
		}
		const auto n = static_cast<double>(extent);
		const auto map = [range, n] (double value)
		{
			auto shift =
				n * (range.low + (range.high - range.low) * value);
			return range.is_whole ? std::round(shift) : shift;
		};
		auto *data = get_host_data(array_ref(result));
		for (std::size_t i = 0; i < count; ++i)
		{
			if (type == numerical_type::float32)
			{
				auto &value = static_cast<float*>(data)[i];
				value = static_cast<float>(map(static_cast<double>(value)));
			}
			else
			{
				auto &value = static_cast<double*>(data)[i];
				value = map(value);
			}
		}
		return result;
	};
}

/// The spectra and shifts of a translation.
struct translation_shape
{
	/// The batch extents of the spectra.
	shape_type spectra;
	/// The batch extents of the shifts.
	shape_type shifts;
	/// The number of pixels n along each axis of an image.
	std::size_t extent;
};

/// The case of a translation, its spectra drawn from [-1, 1], or from the
/// notable values when @p is_notable.
differential_case make_translation_case(
	numerical_type shift_type,
	numerical_type spectrum_type,
	const translation_shape &shape,
	const shift_range &range,
	bool is_notable
)
{
	auto spectra = shape.spectra;
	spectra.push_back(shape.extent);
	spectra.push_back(shape.extent / 2 + 1);
	auto shifts = shape.shifts;
	shifts.push_back(2);

	differential_case result(
		std::make_shared<em::translate_half_spectrum_2d_operation>(),
		{
			operand_specification(spectra, spectrum_type),
			operand_specification(shifts, shift_type),
		},
		{
			is_notable ? value_domain::make_notable() : value_domain(-1.0, 1.0),
			value_domain(0.0, 1.0),
		},
		{ cuda::make_translation_tolerance() }
	);
	result.set_preparation(1, make_shift_preparation(range, shape.extent));
	return result;
}

/// Check that every translation agrees with the CPU for both types and
/// every range of shifts, with the assignments a maker gives.
template <typename MakeAssignments>
void check_translations(
	const differential_run &runner,
	const std::vector<translation_shape> &shapes,
	bool is_notable,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto &types : shift_types)
	{
		for (const auto &range : shift_ranges)
		{
			for (const auto &shape : shapes)
			{
				const auto test = make_translation_case(
					types.first,
					types.second,
					shape,
					range,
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
	CHECK( compared > 0 );
}

/// A resizing of a batch of spectra of images or volumes.
struct resize_shape
{
	/// The batch extents of the spectra.
	shape_type batch;
	/// The number of samples n along each axis of a signal.
	std::size_t extent;
	/// The number of samples m along each axis of a resized signal.
	std::size_t resized_extent;
	/// The number of axes of a signal, 2 or 3.
	std::size_t rank;
};

/// The case of a resizing, its spectra drawn from the notable values,
/// which it copies as they are.
differential_case make_resize_case(
	numerical_type type,
	const resize_shape &shape
)
{
	auto spectra = shape.batch;
	spectra.insert(spectra.end(), shape.rank - 1, shape.extent);
	spectra.push_back(shape.extent / 2 + 1);
	std::shared_ptr<const operation> op;
	if (shape.rank == 2)
	{
		op = std::make_shared<em::resize_half_spectrum_2d_operation>(
			shape.resized_extent
		);
	}
	else
	{
		op = std::make_shared<em::resize_half_spectrum_3d_operation>(
			shape.resized_extent
		);
	}
	return differential_case(
		std::move(op),
		{ operand_specification(spectra, type) },
		{ value_domain::make_notable() },
		{ cuda::tolerance() }
	);
}

/// Check that every resizing agrees with the CPU bit for bit for both
/// types, with the assignments a maker gives.
template <typename MakeAssignments>
void check_resizes(
	const differential_run &runner,
	const std::vector<resize_shape> &shapes,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : spectrum_types)
	{
		for (const auto &shape : shapes)
		{
			const auto test = make_resize_case(type, shape);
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

/// Odd and even extents, a single pixel, a batch of every rank the kernel
/// walks, with one of more than three axes the host walks, and shifts
/// broadcast against the spectra and the other way.
const std::vector<translation_shape> swept_translations = {
	{ { 5 }, { 5 }, 1 },
	{ { 5 }, { 5 }, 2 },
	{ { 5 }, { 5 }, 3 },
	{ { 7 }, { 7 }, 64 },
	{ { 7 }, { 7 }, 65 },
	{ {}, {}, 128 },
	{ { 3, 4 }, { 3, 4 }, 6 },
	{ { 2, 3, 2 }, { 2, 3, 2 }, 5 },
	{ { 2, 1, 3, 2 }, { 2, 1, 3, 2 }, 4 },
	{ { 4 }, {}, 8 },
	{ {}, { 6 }, 9 },
	{ { 3, 1 }, { 1, 4 }, 6 },
};

/// Every pair of the extents 1 to 5, 8 and 9 into each other, of images or
/// volumes.
std::vector<resize_shape> list_resize_pairs(std::size_t rank)
{
	const std::vector<std::size_t> extents = { 1, 2, 3, 4, 5, 8, 9 };
	std::vector<resize_shape> result;
	for (const auto extent : extents)
	{
		for (const auto resized : extents)
		{
			result.push_back({ { 3 }, extent, resized, rank });
		}
	}
	return result;
}

/// Cropping, padding and copying, odd and even, over a batch of every rank
/// the kernel walks and one of more than three axes.
const std::vector<resize_shape> swept_resizes = {
	{ { 5 }, 8, 5, 2 },
	{ { 5 }, 5, 8, 2 },
	{ { 5 }, 7, 7, 2 },
	{ {}, 64, 33, 2 },
	{ { 3, 4 }, 6, 9, 2 },
	{ { 2, 3, 2 }, 9, 4, 2 },
	{ { 2, 1, 3, 2 }, 4, 6, 2 },
};

/// As swept_resizes, of volumes.
const std::vector<resize_shape> swept_volume_resizes = {
	{ { 3 }, 8, 5, 3 },
	{ { 3 }, 5, 8, 3 },
	{ { 3 }, 7, 7, 3 },
	{ {}, 16, 9, 3 },
	{ { 2, 3 }, 4, 7, 3 },
	{ { 2, 3, 2 }, 5, 4, 3 },
	{ { 2, 1, 3, 2 }, 3, 4, 3 },
};

/// The types of a radial operation.
const std::vector<numerical_type> radial_types = {
	numerical_type::float32,
	numerical_type::float64,
};

/// A batch of half spectra of images or volumes, and their profiles.
struct radial_shape
{
	/// The batch extents.
	shape_type batch;
	/// The number of samples N along each axis of the signal.
	std::size_t extent;
	/// The number of axes of the signal, 2 or 3.
	std::size_t rank;
};

/// The core of the half spectrum of a shape after its batch.
shape_type make_half_spectrum_shape(const radial_shape &shape)
{
	auto result = shape.batch;
	for (std::size_t axis = 0; axis + 1 < shape.rank; ++axis)
	{
		result.push_back(shape.extent);
	}
	result.push_back(shape.extent / 2 + 1);
	return result;
}

/// The case of a spreading of profiles over half spectra, which it copies
/// as they are.
differential_case make_radial_map_case(
	numerical_type type,
	const radial_shape &shape,
	bool is_notable
)
{
	auto profiles = shape.batch;
	profiles.push_back(shape.extent / 2 + 1);
	std::shared_ptr<const operation> op;
	if (shape.rank == 2)
	{
		op = std::make_shared<em::radial_half_spectrum_2d_operation>(
			shape.extent
		);
	}
	else
	{
		op = std::make_shared<em::radial_half_spectrum_3d_operation>(
			shape.extent
		);
	}
	return differential_case(
		std::move(op),
		{ operand_specification(profiles, type) },
		{ is_notable ? value_domain::make_notable() : value_domain(-1.0, 1.0) },
		{ cuda::tolerance() }
	);
}

/// The case of a radial average of half spectra. The device adds the
/// elements of each shell in the CPU's order and rounds as it does, so the
/// averages agree bit for bit.
differential_case make_radial_average_case(
	numerical_type type,
	const radial_shape &shape,
	bool is_notable
)
{
	std::shared_ptr<const operation> op;
	if (shape.rank == 2)
	{
		op = std::make_shared<em::half_spectrum_radial_average_2d_operation>();
	}
	else
	{
		op = std::make_shared<em::half_spectrum_radial_average_3d_operation>();
	}
	return differential_case(
		std::move(op),
		{ operand_specification(make_half_spectrum_shape(shape), type) },
		{ is_notable ? value_domain::make_notable() : value_domain(-1.0, 1.0) },
		{ cuda::tolerance() }
	);
}

/// The case of a radial power of the complex half spectra of a real type.
/// The device squares and adds the elements of each shell in the CPU's
/// order and rounds as it does, so the powers agree bit for bit.
differential_case make_radial_power_case(
	numerical_type type,
	const radial_shape &shape,
	bool is_notable
)
{
	std::shared_ptr<const operation> op;
	if (shape.rank == 2)
	{
		op = std::make_shared<em::half_spectrum_radial_power_2d_operation>();
	}
	else
	{
		op = std::make_shared<em::half_spectrum_radial_power_3d_operation>();
	}
	return differential_case(
		std::move(op),
		{
			operand_specification(
				make_half_spectrum_shape(shape), make_complex(type)
			)
		},
		{ is_notable ? value_domain::make_notable() : value_domain(-1.0, 1.0) },
		{ cuda::tolerance() }
	);
}

/// The operation that compares two half spectra of images or volumes over
/// their shells.
enum class radial_comparison
{
	cross_power,
	correlation
};

std::shared_ptr<const operation> make_radial_comparison(
	radial_comparison comparison,
	std::size_t rank
)
{
	if (comparison == radial_comparison::cross_power)
	{
		if (rank == 2)
		{
			return std::make_shared<
				em::half_spectrum_radial_cross_power_2d_operation
			>();
		}
		return std::make_shared<
			em::half_spectrum_radial_cross_power_3d_operation
		>();
	}
	if (rank == 2)
	{
		return std::make_shared<
			em::half_spectrum_radial_correlation_2d_operation
		>();
	}
	return std::make_shared<
		em::half_spectrum_radial_correlation_3d_operation
	>();
}

/// The case of a radial comparison of the complex half spectra of a real
/// type, the second without batch axes if asked for. The device multiplies
/// and adds the elements of each shell in the CPU's order and rounds as it
/// does, the square roots and the division included, so the results agree
/// bit for bit.
differential_case make_radial_comparison_case(
	radial_comparison comparison,
	numerical_type type,
	const radial_shape &shape,
	bool is_broadcast,
	bool is_notable
)
{
	const auto domain =
		is_notable ? value_domain::make_notable() : value_domain(-1.0, 1.0);
	const radial_shape second = {
		is_broadcast ? shape_type() : shape.batch, shape.extent, shape.rank
	};
	return differential_case(
		make_radial_comparison(comparison, shape.rank),
		{
			operand_specification(
				make_half_spectrum_shape(shape), make_complex(type)
			),
			operand_specification(
				make_half_spectrum_shape(second), make_complex(type)
			)
		},
		{ domain, domain },
		{ cuda::tolerance() }
	);
}

/// The case of the count of the frequencies of each shell. Both sides count
/// in integers and round once, so the counts agree bit for bit.
differential_case make_radial_count_case(
	numerical_type type,
	const radial_shape &shape
)
{
	std::shared_ptr<const operation> op;
	if (shape.rank == 2)
	{
		op = std::make_shared<em::half_spectrum_radial_count_2d_operation>(
			shape.extent
		);
	}
	else
	{
		op = std::make_shared<em::half_spectrum_radial_count_3d_operation>(
			shape.extent
		);
	}
	return differential_case(
		std::move(op),
		{ operand_specification({ shape.extent / 2 + 1 }, type) },
		{},
		{},
		{ cuda::tolerance() }
	);
}

/// Check that every case a maker gives agrees with the CPU for both types,
/// with the assignments another maker gives.
template <typename MakeCase, typename MakeAssignments>
void check_radial(
	const differential_run &runner,
	const std::vector<radial_shape> &shapes,
	MakeCase make_case,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : radial_types)
	{
		for (const auto &shape : shapes)
		{
			const auto test = make_case(type, shape);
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
	CHECK( compared > 0 );
}

/// Odd and even extents, one and two samples, batches of every rank the
/// kernel walks, with one of more than three axes, for images and volumes.
const std::vector<radial_shape> swept_radials = {
	{ { 5 }, 1, 2 },
	{ { 5 }, 2, 2 },
	{ { 5 }, 3, 2 },
	{ { 7 }, 64, 2 },
	{ { 7 }, 65, 2 },
	{ {}, 128, 2 },
	{ { 3, 4 }, 6, 2 },
	{ { 2, 3, 2 }, 5, 2 },
	{ { 2, 1, 3, 2 }, 4, 2 },
	{ { 3 }, 1, 3 },
	{ { 3 }, 2, 3 },
	{ { 3 }, 5, 3 },
	{ { 2 }, 16, 3 },
	{ { 2 }, 17, 3 },
	{ {}, 32, 3 },
	{ { 2, 3 }, 6, 3 },
};

/// Large spectra and batches. The 20000 images of 64, of 8 slabs of 33
/// shells, take the average's scratch past
/// `REXLIB_CUDA_HALF_SPECTRUM_RADIAL_SCRATCH_BYTES` and are taken in two
/// groups.
const std::vector<radial_shape> large_radials = {
	{ {}, 2048, 2 },
	{ { 3 }, 512, 2 },
	{ {}, 128, 3 },
	{ { 500 }, 32, 3 },
	{ { 20000 }, 64, 2 },
	{ { 64 }, 1024, 2 },
	{ { 4000 }, 16, 3 },
	{ { 60000 }, 8, 2 },
};

/// Odd and even extents of the counts, one and two samples included, for
/// images and volumes.
const std::vector<radial_shape> counted_radials = {
	{ {}, 1, 2 },
	{ {}, 2, 2 },
	{ {}, 3, 2 },
	{ {}, 64, 2 },
	{ {}, 65, 2 },
	{ {}, 4096, 2 },
	{ {}, 1, 3 },
	{ {}, 2, 3 },
	{ {}, 3, 3 },
	{ {}, 16, 3 },
	{ {}, 65, 3 },
	{ {}, 256, 3 },
};

/// Empty batches.
const std::vector<radial_shape> empty_radials = {
	{ { 0 }, 8, 2 },
	{ { 3, 0 }, 5, 2 },
	{ { 0 }, 6, 3 },
};

/// Make the maker of the layout sweep over the memories of the device.
std::vector<placement_assignment> make_device_sweep(
	const differential_case &test
)
{
	return cuda::make_layout_sweep(test, make_span(device_memories));
}

} // anonymous namespace

TEST_CASE(
	"translate_half_spectrum_2d should agree with the CPU wherever its "
	"operands lie",
	"[cuda][em][spectrum]"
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
	check_translations(
		runner,
		swept_translations,
		false,
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"translate_half_spectrum_2d should agree with the CPU when it writes "
	"over the spectrum",
	"[cuda][em][spectrum]"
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
	const std::vector<operand_placement> placements = {
		operand_placement(
			operand_placement::layout::contiguous,
			placement_memory::device
		),
		operand_placement(
			operand_placement::layout::strided,
			placement_memory::device
		),
		operand_placement(
			operand_placement::layout::contiguous,
			placement_memory::host
		),
	};
	check_translations(
		runner,
		{ { { 5 }, { 5 }, 6 }, { { 3 }, {}, 9 } },
		false,
		[&placements] (const differential_case &test)
		{
			std::vector<placement_assignment> result;
			for (const auto &placement : placements)
			{
				const auto assignments =
					cuda::make_in_place_assignments(test, placement);
				REQUIRE( !assignments.empty() );
				result.insert(
					result.end(),
					assignments.begin(),
					assignments.end()
				);
			}
			return result;
		}
	);
}

TEST_CASE(
	"translate_half_spectrum_2d should agree with the CPU on large spectra "
	"and batches",
	"[cuda][em][spectrum]"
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
	check_translations(
		runner,
		{
			{ {}, {}, 2048 },
			{ { 50 }, { 50 }, 256 },
			{ { 3000 }, { 3000 }, 8 },
			// A block rebuilds the maps of many groups of images.
			{ { 60000 }, { 60000 }, 8 },
		},
		false,
		make_contiguous
	);
}

TEST_CASE(
	"translate_half_spectrum_2d should agree with the CPU on notable spectra",
	"[cuda][em][spectrum]"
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
	check_translations(
		runner,
		{ { { 40 }, { 40 }, 8 }, { { 40 }, { 40 }, 9 } },
		true,
		make_contiguous
	);
}

TEST_CASE(
	"translate_half_spectrum_2d should agree with the CPU over an empty "
	"batch",
	"[cuda][em][spectrum]"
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
	check_translations(
		runner,
		{
			{ { 0 }, { 0 }, 8 },
			{ { 3, 0 }, { 3, 0 }, 5 },
			{ { 0 }, {}, 6 },
			{ { 2, 0 }, { 1 }, 7 },
		},
		false,
		make_contiguous
	);
}

TEST_CASE(
	"resize_half_spectrum_2d should agree with the CPU bit for bit wherever "
	"its operands lie",
	"[cuda][em][spectrum]"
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
	check_resizes(
		runner,
		swept_resizes,
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"resize_half_spectrum_2d should agree with the CPU bit for bit between "
	"every pair of small extents",
	"[cuda][em][spectrum]"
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
	check_resizes(runner, list_resize_pairs(2), make_contiguous);
}

TEST_CASE(
	"resize_half_spectrum_2d should agree with the CPU bit for bit on large "
	"spectra, large batches and empty batches",
	"[cuda][em][spectrum]"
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
	check_resizes(
		runner,
		{
			{ {}, 2048, 1024, 2 },
			{ { 20 }, 256, 512, 2 },
			// A block rebuilds the maps of many groups of images.
			{ { 60000 }, 8, 6, 2 },
			{ { 0 }, 8, 4, 2 },
			{ { 3, 0 }, 5, 9, 2 },
		},
		make_contiguous
	);
}

TEST_CASE(
	"resize_half_spectrum_3d should agree with the CPU bit for bit wherever "
	"its operands lie",
	"[cuda][em][spectrum]"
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
	check_resizes(
		runner,
		swept_volume_resizes,
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"resize_half_spectrum_3d should agree with the CPU bit for bit between "
	"every pair of small extents",
	"[cuda][em][spectrum]"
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
	check_resizes(runner, list_resize_pairs(3), make_contiguous);
}

TEST_CASE(
	"resize_half_spectrum_3d should agree with the CPU bit for bit on large "
	"spectra, large batches and empty batches",
	"[cuda][em][spectrum]"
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
	check_resizes(
		runner,
		{
			{ {}, 128, 192, 3 },
			{ { 20 }, 64, 32, 3 },
			// A block rebuilds the maps of many groups of volumes.
			{ { 20000 }, 4, 6, 3 },
			{ { 0 }, 8, 4, 3 },
			{ { 3, 0 }, 5, 9, 3 },
		},
		make_contiguous
	);
}

TEST_CASE(
	"radial_half_spectrum_2d and radial_half_spectrum_3d should agree with "
	"the CPU bit for bit wherever their operands lie",
	"[cuda][em][spectrum]"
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
	check_radial(
		runner,
		swept_radials,
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_map_case(type, shape, false);
		},
		make_device_sweep
	);
}

TEST_CASE(
	"radial_half_spectrum_2d and radial_half_spectrum_3d should agree with "
	"the CPU bit for bit on large, empty and notable operands",
	"[cuda][em][spectrum]"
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
	const auto make_case = [] (numerical_type type, const radial_shape &shape)
	{
		return make_radial_map_case(type, shape, false);
	};
	check_radial(runner, large_radials, make_case, make_contiguous);
	check_radial(runner, empty_radials, make_case, make_contiguous);
	check_radial(
		runner,
		{ { { 40 }, 8, 2 }, { { 40 }, 9, 2 }, { { 10 }, 7, 3 } },
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_map_case(type, shape, true);
		},
		make_contiguous
	);
}

TEST_CASE(
	"half_spectrum_radial_average_2d and half_spectrum_radial_average_3d "
	"should agree with the CPU bit for bit wherever their operands lie",
	"[cuda][em][spectrum]"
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
	check_radial(
		runner,
		swept_radials,
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_average_case(type, shape, false);
		},
		make_device_sweep
	);
}

TEST_CASE(
	"half_spectrum_radial_average_2d and half_spectrum_radial_average_3d "
	"should agree with the CPU bit for bit on large, empty and notable "
	"operands",
	"[cuda][em][spectrum]"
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
	const auto make_case = [] (numerical_type type, const radial_shape &shape)
	{
		return make_radial_average_case(type, shape, false);
	};
	check_radial(runner, large_radials, make_case, make_contiguous);
	check_radial(runner, empty_radials, make_case, make_contiguous);
	// The infinities and the largest values of float64 overflow the sums;
	// both sides round the product and the sum apart.
	check_radial(
		runner,
		{
			{ { 40 }, 8, 2 },
			{ { 40 }, 9, 2 },
			{ { 10 }, 7, 3 },
			{ { 4000 }, 8, 2 },
		},
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_average_case(type, shape, true);
		},
		make_contiguous
	);
}

TEST_CASE(
	"half_spectrum_radial_count_2d and half_spectrum_radial_count_3d should "
	"agree with the CPU wherever their counts lie",
	"[cuda][em][spectrum]"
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

	check_radial(
		runner,
		counted_radials,
		make_radial_count_case,
		make_device_sweep
	);
}

TEST_CASE(
	"half_spectrum_radial_power_2d and half_spectrum_radial_power_3d "
	"should agree with the CPU bit for bit wherever their operands lie",
	"[cuda][em][spectrum]"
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
	check_radial(
		runner,
		swept_radials,
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_power_case(type, shape, false);
		},
		make_device_sweep
	);
}

TEST_CASE(
	"half_spectrum_radial_power_2d and half_spectrum_radial_power_3d "
	"should agree with the CPU bit for bit on large, empty and notable "
	"operands",
	"[cuda][em][spectrum]"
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
	const auto make_case = [] (numerical_type type, const radial_shape &shape)
	{
		return make_radial_power_case(type, shape, false);
	};
	check_radial(runner, large_radials, make_case, make_contiguous);
	check_radial(runner, empty_radials, make_case, make_contiguous);
	// The infinities and the largest values of float64 overflow the squares
	// and the sums; both sides round each product and each sum apart.
	check_radial(
		runner,
		{
			{ { 40 }, 8, 2 },
			{ { 40 }, 9, 2 },
			{ { 10 }, 7, 3 },
			{ { 4000 }, 8, 2 },
		},
		[] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_power_case(type, shape, true);
		},
		make_contiguous
	);
}

TEST_CASE(
	"the radial cross powers and correlations should agree with the CPU bit "
	"for bit wherever their operands lie",
	"[cuda][em][spectrum]"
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
	const auto comparison = GENERATE(
		radial_comparison::cross_power, radial_comparison::correlation
	);
	const auto is_broadcast = GENERATE(false, true);
	check_radial(
		runner,
		swept_radials,
		[comparison, is_broadcast]
		(numerical_type type, const radial_shape &shape)
		{
			return make_radial_comparison_case(
				comparison, type, shape, is_broadcast, false
			);
		},
		make_device_sweep
	);
}

TEST_CASE(
	"the radial cross powers and correlations should agree with the CPU bit "
	"for bit on large, empty and notable operands",
	"[cuda][em][spectrum]"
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
	const auto comparison = GENERATE(
		radial_comparison::cross_power, radial_comparison::correlation
	);
	const auto make_case = [comparison]
		(numerical_type type, const radial_shape &shape)
	{
		return make_radial_comparison_case(
			comparison, type, shape, false, false
		);
	};
	check_radial(runner, large_radials, make_case, make_contiguous);
	check_radial(runner, empty_radials, make_case, make_contiguous);
	check_radial(
		runner,
		{
			{ { 40 }, 8, 2 },
			{ { 40 }, 9, 2 },
			{ { 10 }, 7, 3 },
			{ { 4000 }, 8, 2 },
			{ { 4000 }, 1, 2 },
		},
		[comparison] (numerical_type type, const radial_shape &shape)
		{
			return make_radial_comparison_case(
				comparison, type, shape, false, true
			);
		},
		make_contiguous
	);
}
