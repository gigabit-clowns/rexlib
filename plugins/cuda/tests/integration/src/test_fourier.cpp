// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/operand_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/tolerance.hpp"
#include "differential/value_domain.hpp"
#include "fourier/fourier_tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/fourier/fft_operation.hpp>
#include <rexlib/ops/fourier/fftshift_operation.hpp>
#include <rexlib/ops/fourier/fourier_normalization.hpp>
#include <rexlib/ops/fourier/ifft_operation.hpp>
#include <rexlib/ops/fourier/ifftshift_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

using namespace rexlib;
using cuda::differential_case;
using cuda::differential_run;
using cuda::operand_placement;
using cuda::placement_assignment;
using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

namespace
{

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// A shift of an array along some of its axes.
struct shift_shapes
{
	shape_type extents;
	ops::axis_list axes;
};

/// The two shifts, which differ only on axes of odd extent.
enum class shift_kind
{
	forward,
	inverse,
};

/// A shift, compared exactly.
differential_case make_shift_case(
	shift_kind kind,
	numerical_type type,
	const shift_shapes &shapes
)
{
	const ops::axis_selection axes(shapes.axes);
	std::shared_ptr<const operation> operation;
	if (kind == shift_kind::forward)
	{
		operation = std::make_shared<ops::fftshift_operation>(axes);
	}
	else
	{
		operation = std::make_shared<ops::ifftshift_operation>(axes);
	}
	return differential_case(
		std::move(operation),
		{ operand_specification(shapes.extents, type) },
		{ cuda::value_domain() },
		{ cuda::tolerance() }
	);
}

/// Every element type: a shift admits any.
std::vector<numerical_type> make_every_type()
{
	std::vector<numerical_type> result;
	for (std::size_t index = 0;
		index < static_cast<std::size_t>(numerical_type::count); ++index)
	{
		result.push_back(static_cast<numerical_type>(index));
	}
	return result;
}

/// A contiguous array in host memory of a context, holding these bytes.
array make_array_of_bytes(
	const shape_type &extents,
	numerical_type type,
	const std::vector<unsigned char> &bytes,
	const execution_context &context
)
{
	auto result = empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
	std::memcpy(
		get_host_data(array_ref(result)),
		bytes.data(),
		bytes.size()
	);
	return result;
}

/// Read the bytes of a contiguous array in host memory.
std::vector<unsigned char> read_bytes(const array &arr)
{
	const auto size = get_size(arr.get_descriptor().get_data_type()) *
		arr.get_descriptor().get_layout().compute_element_count();
	const auto *data = static_cast<const unsigned char*>(
		get_host_data(const_array_ref(arr))
	);
	return std::vector<unsigned char>(data, data + size);
}

template <typename T>
std::vector<unsigned char> to_bytes(const std::vector<T> &values)
{
	std::vector<unsigned char> result(values.size() * sizeof(T));
	std::memcpy(result.data(), values.data(), result.size());
	return result;
}

/// Shift every axis of an array given by its bytes on a context, in device
/// memory there, and read back the bytes of the result.
std::vector<unsigned char> shift_bytes(
	shift_kind kind,
	numerical_type type,
	const shape_type &extents,
	const std::vector<unsigned char> &bytes,
	const execution_context &context
)
{
	const auto host = make_array_of_bytes(extents, type, bytes, context);
	const auto value = to_device_copy(host, context);
	const auto result = kind == shift_kind::forward
		? fftshift(value, context)
		: ifftshift(value, context);
	return read_bytes(to_host_copy(result, context));
}

/// A transform of an array along some of its axes.
struct transform_shapes
{
	shape_type extents;
	std::vector<std::size_t> axes;
};

/// The three conventions.
const std::vector<ops::fourier_normalization> normalizations = {
	ops::fourier_normalization::backward,
	ops::fourier_normalization::ortho,
	ops::fourier_normalization::forward,
};

/// The operation of a transform.
std::shared_ptr<const operation> make_transform_operation(
	ops::fourier_direction direction,
	const std::vector<std::size_t> &axes,
	ops::fourier_normalization normalization
)
{
	ops::axis_list list(axes.begin(), axes.end());
	if (direction == ops::fourier_direction::forward)
	{
		return std::make_shared<ops::fft_operation>(
			std::move(list),
			normalization
		);
	}
	return std::make_shared<ops::ifft_operation>(
		std::move(list),
		normalization
	);
}

/// A transform, its inputs drawn from [-1, 1] and compared within the
/// bound of @ref cuda::make_fourier_tolerance; the output is the library's,
/// or given when @p is_output_given.
differential_case make_transform_case(
	ops::fourier_direction direction,
	numerical_type type,
	const transform_shapes &shapes,
	ops::fourier_normalization normalization,
	bool is_output_given = false
)
{
	auto operation =
		make_transform_operation(direction, shapes.axes, normalization);
	const auto output_type = make_complex(type);
	auto tolerance = cuda::make_fourier_tolerance(
		output_type,
		shapes.axes,
		normalization,
		direction
	);
	if (!is_output_given)
	{
		return differential_case(
			std::move(operation),
			{ operand_specification(shapes.extents, type) },
			{ cuda::value_domain(-1.0, 1.0) },
			{ std::move(tolerance) }
		);
	}
	return differential_case(
		std::move(operation),
		{ operand_specification(shapes.extents, output_type) },
		{ operand_specification(shapes.extents, type) },
		{ cuda::value_domain(-1.0, 1.0) },
		{ std::move(tolerance) }
	);
}

/// The element types a transform takes: real ones only forward.
std::vector<numerical_type> list_transform_types(
	ops::fourier_direction direction
)
{
	if (direction == ops::fourier_direction::forward)
	{
		return {
			numerical_type::float32,
			numerical_type::float64,
			numerical_type::complex_float32,
			numerical_type::complex_float64,
		};
	}
	return {
		numerical_type::complex_float32,
		numerical_type::complex_float64,
	};
}

/// Describe a transform for a message.
std::string describe_transform(
	ops::fourier_direction direction,
	numerical_type type,
	const transform_shapes &shapes,
	ops::fourier_normalization normalization
)
{
	std::ostringstream os;
	os << direction << " " << to_string(type) << " extents (";
	for (const auto extent : shapes.extents)
	{
		os << extent << ",";
	}
	os << ") axes (";
	for (const auto axis : shapes.axes)
	{
		os << axis << ",";
	}
	os << ") " << normalization;
	return os.str();
}

/// A contiguous assignment in device memory.
placement_assignment make_contiguous_assignment(const differential_case &test)
{
	return cuda::make_uniform_assignment(
		test,
		operand_placement(placement_layout::contiguous, placement_memory::device)
	);
}

} // anonymous namespace

TEST_CASE(
	"fftshift and ifftshift should agree with the CPU exactly on every type, "
	"along any axes, wherever their operands lie",
	"[cuda][fourier]"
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
	// Even and odd extents; every axis and some; four axes shifted at once;
	// axes of one element; no elements.
	const std::vector<shift_shapes> shifts = {
		{ { 8 }, ops::axis_list{ 0 } },
		{ { 7 }, ops::axis_list{ 0 } },
		{ { 6, 9 }, ops::axis_list{ 0, 1 } },
		{ { 6, 9 }, ops::axis_list{ 1 } },
		{ { 5, 6, 7 }, ops::axis_list{ 0, 1, 2 } },
		{ { 5, 6, 7 }, ops::axis_list{ 1 } },
		{ { 3, 2, 5, 4, 3 }, ops::axis_list{ 0, 2, 3, 4 } },
		{ { 1, 5, 1 }, ops::axis_list{ 0, 1, 2 } },
		{ { 0, 5 }, ops::axis_list{ 0, 1 } },
	};
	const auto types = make_every_type();

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto kind : { shift_kind::forward, shift_kind::inverse })
	{
		for (const auto type : types)
		{
			for (const auto &shift : shifts)
			{
				const auto test = make_shift_case(kind, type, shift);
				const auto assignments = cuda::make_layout_sweep(
					test,
					make_span(device_memories)
				);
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

TEST_CASE(
	"fftshift and ifftshift should agree with the CPU on large arrays",
	"[cuda][fourier]"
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
	const std::vector<shift_shapes> shifts = {
		{ { 1023, 2049 }, ops::axis_list{ 0, 1 } },
		{ { 64, 63, 65 }, ops::axis_list{ 0, 1, 2 } },
		{ { 300, 33, 34 }, ops::axis_list{ 1, 2 } },
	};
	const std::vector<numerical_type> types = {
		numerical_type::uint8,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::complex_float64,
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto kind : { shift_kind::forward, shift_kind::inverse })
	{
		for (const auto type : types)
		{
			for (const auto &shift : shifts)
			{
				const auto test = make_shift_case(kind, type, shift);
				const std::vector<placement_assignment> assignments = {
					cuda::make_uniform_assignment(
						test,
						operand_placement(
							placement_layout::contiguous,
							placement_memory::device
						)
					),
				};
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

TEST_CASE(
	"fftshift and ifftshift should give the bits of the CPU, NaN payloads "
	"included",
	"[cuda][fourier]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	// NaNs of distinct payloads and signs, quiet and signalling.
	const std::vector<std::uint32_t> float32_bits = {
		0x7fc00001U, 0xff800123U, 0x7f800001U, 0x80000000U, 0x7fbfffffU,
	};
	const std::vector<std::uint64_t> float64_bits = {
		0x7ff8000000000001ULL, 0xfff0000000012345ULL, 0x8000000000000000ULL,
		0x7ff0000000000001ULL, 0x0000000000000001ULL,
	};
	const std::vector<std::uint16_t> float16_bits = {
		0x7e01U, 0xfc23U, 0x8000U, 0x7c01U, 0x0001U,
	};
	const std::vector<std::pair<numerical_type, std::vector<unsigned char>>>
		values = {
			{ numerical_type::float32, to_bytes(float32_bits) },
			{ numerical_type::float64, to_bytes(float64_bits) },
			{ numerical_type::float16, to_bytes(float16_bits) },
		};
	const shape_type extents = { 5 };

	for (const auto kind : { shift_kind::forward, shift_kind::inverse })
	{
		for (const auto &entry : values)
		{
			INFO( "type " << static_cast<int>(entry.first) );
			const auto expected = shift_bytes(
				kind,
				entry.first,
				extents,
				entry.second,
				fixture.get_cpu_context()
			);
			const auto actual = shift_bytes(
				kind,
				entry.first,
				extents,
				entry.second,
				fixture.get_context()
			);
			CHECK( actual == expected );
		}
	}
}

TEST_CASE(
	"ifftshift should undo fftshift on the device",
	"[cuda][fourier]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto &context = fixture.get_context();
	std::vector<std::int32_t> values(5 * 6 * 7);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		values[i] = static_cast<std::int32_t>(i);
	}
	const shape_type extents = { 5, 6, 7 };
	const auto bytes = to_bytes(values);
	const auto host = make_array_of_bytes(
		extents,
		numerical_type::int32,
		bytes,
		context
	);
	const auto value = to_device_copy(host, context);

	const auto there = fftshift(value, context);
	const auto back = ifftshift(there, context);

	CHECK( read_bytes(to_host_copy(back, context)) == bytes );
	CHECK( read_bytes(to_host_copy(there, context)) != bytes );
}

TEST_CASE(
	"fft and ifft should agree with the CPU along up to three axes, under "
	"every normalization, wherever their operands lie",
	"[cuda][fourier]"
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
	// The last axis, the first, two, two out of order, three; no axes;
	// axes of one element; no elements in a batch axis.
	const std::vector<transform_shapes> transforms = {
		{ { 16 }, { 0 } },
		{ { 7, 6 }, { 1 } },
		{ { 6, 7 }, { 0 } },
		{ { 4, 5, 6 }, { 0, 1 } },
		{ { 3, 4, 5 }, { 2, 0 } },
		{ { 3, 5, 4 }, { 0, 1, 2 } },
		{ { 4, 3 }, {} },
		{ { 1, 5, 1 }, { 0, 1, 2 } },
		{ { 0, 8 }, { 1 } },
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto direction :
		{ ops::fourier_direction::forward, ops::fourier_direction::inverse })
	{
		for (const auto type : list_transform_types(direction))
		{
			for (const auto &transform : transforms)
			{
				for (const auto normalization : normalizations)
				{
					const auto test = make_transform_case(
						direction,
						type,
						transform,
						normalization
					);
					const auto assignments = cuda::make_layout_sweep(
						test,
						make_span(device_memories)
					);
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

namespace
{

/// Powers of two, primes that cuFFT runs through Bluestein's algorithm,
/// mixed radices, large arrays and a large batch.
const std::vector<transform_shapes> sized_transforms = {
	{ { 1 }, { 0 } },
	{ { 2 }, { 0 } },
	{ { 1024 }, { 0 } },
	{ { 1 << 20 }, { 0 } },
	{ { 127 }, { 0 } },
	{ { 4099 }, { 0 } },
	{ { 210 }, { 0 } },
	{ { 2310 }, { 0 } },
	{ { 64, 4096 }, { 1 } },
	{ { 4096, 64 }, { 0 } },
	{ { 256, 256 }, { 0, 1 } },
	{ { 101, 210 }, { 0, 1 } },
	{ { 32, 32, 32 }, { 0, 1, 2 } },
	{ { 17, 30, 49 }, { 0, 1, 2 } },
	{ { 6, 20, 30, 7 }, { 1, 2, 3 } },
};

} // anonymous namespace

TEST_CASE(
	"fft and ifft should agree with the CPU on every kind of size",
	"[cuda][fourier]"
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
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto direction :
		{ ops::fourier_direction::forward, ops::fourier_direction::inverse })
	{
		for (const auto type : list_transform_types(direction))
		{
			for (const auto &transform : sized_transforms)
			{
				const auto test = make_transform_case(
					direction,
					type,
					transform,
					ops::fourier_normalization::backward
				);
				const std::vector<placement_assignment> assignments = {
					make_contiguous_assignment(test),
				};
				compared += cuda::check_agreement(
					runner,
					test,
					make_span(assignments),
					seed
				);
				++seed;
			}
		}
	}
	CHECK( compared > 0 );
}

TEST_CASE(
	"fft and ifft should report how much of their bound they use",
	"[.][cuda][fourier][fourier_bound]"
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
	std::uint64_t seed = 1;
	for (const auto direction :
		{ ops::fourier_direction::forward, ops::fourier_direction::inverse })
	{
		for (const auto type : list_transform_types(direction))
		{
			double greatest = 0.0;
			std::string worst;
			for (const auto &transform : sized_transforms)
			{
				for (const auto normalization : normalizations)
				{
					const auto test = make_transform_case(
						direction,
						type,
						transform,
						normalization
					);
					const auto outcome = runner.run(
						test,
						make_contiguous_assignment(test),
						seed++
					);
					CHECK( outcome.agrees() );
					for (const auto &report : outcome.get_reports())
					{
						if (report.get_greatest_distance() > greatest)
						{
							greatest = report.get_greatest_distance();
							worst = describe_transform(
								direction,
								type,
								transform,
								normalization
							);
						}
					}
				}
			}
			WARN(
				direction << " " << to_string(type) << ": greatest fraction "
				"of the bound " << greatest << " (" << worst << ")"
			);
		}
	}
}

TEST_CASE(
	"fft and ifft should agree with the CPU when the output is the input",
	"[cuda][fourier]"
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
	const std::vector<transform_shapes> transforms = {
		{ { 4, 6 }, { 0, 1 } },
		{ { 3, 5, 4 }, { 2, 0 } },
		{ { 6, 7 }, { 0 } },
	};
	const std::vector<operand_placement> placements = {
		operand_placement(placement_layout::contiguous, placement_memory::device),
		operand_placement(placement_layout::strided, placement_memory::device),
		operand_placement(placement_layout::reversed, placement_memory::host),
		operand_placement(placement_layout::transposed, placement_memory::device),
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto direction :
		{ ops::fourier_direction::forward, ops::fourier_direction::inverse })
	{
		for (const auto type : list_transform_types(direction))
		{
			if (get_category(type) != numerical_type_category::complex)
			{
				continue;
			}
			for (const auto &transform : transforms)
			{
				const auto test = make_transform_case(
					direction,
					type,
					transform,
					ops::fourier_normalization::ortho,
					true
				);
				for (const auto &placement : placements)
				{
					const auto assignments =
						cuda::make_in_place_assignments(test, placement);
					REQUIRE( !assignments.empty() );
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

TEST_CASE(
	"fft should leave its input as it was, staged or not",
	"[cuda][fourier]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto &context = fixture.get_context();
	const shape_type extents = { 16, 9 };
	for (const auto type :
		{ numerical_type::complex_float32, numerical_type::float64 })
	{
		INFO( "type " << to_string(type) );
		const auto part_count = get_size(type) / get_size(make_real(type));
		std::vector<unsigned char> bytes(
			extents[0] * extents[1] * get_size(type)
		);
		for (std::size_t i = 0; i < bytes.size(); ++i)
		{
			// Small whole numbers in the high bytes keep the values finite.
			bytes[i] = static_cast<unsigned char>((i * 37 + part_count) % 61);
		}
		const auto host = make_array_of_bytes(extents, type, bytes, context);
		const auto value = to_device_copy(host, context);
		const std::vector<std::ptrdiff_t> both = { 0, 1 };
		const std::vector<std::ptrdiff_t> first = { 0 };

		const auto whole = fft(value, make_span(both), context);
		const auto columns = fft(value, make_span(first), context);

		CHECK( read_bytes(to_host_copy(value, context)) == bytes );
		CHECK(
			whole.get_descriptor().get_data_type() == make_complex(type)
		);
		CHECK(
			columns.get_descriptor().get_data_type() == make_complex(type)
		);
	}
}

TEST_CASE(
	"fft and ifft along four axes should be unsupported on the device",
	"[cuda][fourier]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto &context = fixture.get_context();
	const shape_type extents = { 2, 3, 4, 5 };
	const auto value = to_device_copy(
		empty(
			make_contiguous_array_descriptor(
				make_span(extents),
				numerical_type::complex_float32
			),
			memory_resource_affinity::host,
			context
		),
		context
	);
	const std::vector<std::ptrdiff_t> axes = { 0, 1, 2, 3 };

	CHECK_THROWS_AS(
		fft(value, make_span(axes), context),
		unsupported_operation_error
	);
	CHECK_THROWS_AS(
		ifft(value, make_span(axes), context),
		unsupported_operation_error
	);
}
