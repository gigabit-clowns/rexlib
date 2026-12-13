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
#include "test_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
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
#include <rexlib/ops/fourier/fftshift_operation.hpp>
#include <rexlib/ops/fourier/ifftshift_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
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
