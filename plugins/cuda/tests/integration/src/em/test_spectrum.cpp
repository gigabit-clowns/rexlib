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
#include "spectrum_tolerance.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>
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

/// A resizing of a batch of spectra.
struct resize_shape
{
	/// The batch extents of the spectra.
	shape_type batch;
	/// The number of pixels n along each axis of an image.
	std::size_t extent;
	/// The number of pixels m along each axis of a resized image.
	std::size_t resized_extent;
};

/// The case of a resizing, its spectra drawn from the notable values,
/// which it copies as they are.
differential_case make_resize_case(
	numerical_type type,
	const resize_shape &shape
)
{
	auto spectra = shape.batch;
	spectra.push_back(shape.extent);
	spectra.push_back(shape.extent / 2 + 1);
	return differential_case(
		std::make_shared<em::resize_half_spectrum_2d_operation>(
			shape.resized_extent
		),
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

/// Every pair of the extents 1 to 5, 8 and 9 into each other.
std::vector<resize_shape> list_resize_pairs()
{
	const std::vector<std::size_t> extents = { 1, 2, 3, 4, 5, 8, 9 };
	std::vector<resize_shape> result;
	for (const auto extent : extents)
	{
		for (const auto resized : extents)
		{
			result.push_back({ { 3 }, extent, resized });
		}
	}
	return result;
}

/// Cropping, padding and copying, odd and even, over a batch of every rank
/// the kernel walks and one of more than three axes.
const std::vector<resize_shape> swept_resizes = {
	{ { 5 }, 8, 5 },
	{ { 5 }, 5, 8 },
	{ { 5 }, 7, 7 },
	{ {}, 64, 33 },
	{ { 3, 4 }, 6, 9 },
	{ { 2, 3, 2 }, 9, 4 },
	{ { 2, 1, 3, 2 }, 4, 6 },
};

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
	check_resizes(runner, list_resize_pairs(), make_contiguous);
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
			{ {}, 2048, 1024 },
			{ { 20 }, 256, 512 },
			// A block rebuilds the maps of many groups of images.
			{ { 60000 }, 8, 6 },
			{ { 0 }, 8, 4 },
			{ { 3, 0 }, 5, 9 },
		},
		make_contiguous
	);
}
