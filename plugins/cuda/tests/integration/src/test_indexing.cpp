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
#include <rexlib/functional/indexing.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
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

/// A take of the value along one axis at the indices.
struct take_shapes
{
	shape_type value;
	shape_type indices;
	std::size_t axis;
};

/// A take whose indices name every position of the line, and positions
/// before and after it, which count from the end or take the nearest end.
/// The result is compared exactly.
differential_case make_take_case(
	numerical_type type,
	const take_shapes &shapes
)
{
	const auto extent = static_cast<double>(shapes.value[shapes.axis]);
	return differential_case(
		std::make_shared<ops::take_along_axis_operation>(
			ops::axis_selection(ops::axis_list{ shapes.axis })
		),
		{
			operand_specification(shapes.value, type),
			operand_specification(shapes.indices, numerical_type::int64),
		},
		{
			cuda::value_domain(),
			cuda::value_domain::make_whole_numbers(
				-2 * extent,
				2 * extent - 1
			),
		},
		{ cuda::tolerance() }
	);
}

/// A contiguous array in host memory of a context.
array make_host_array(
	const shape_type &extents,
	numerical_type type,
	const execution_context &context
)
{
	return empty(
		make_contiguous_array_descriptor(make_span(extents), type),
		memory_resource_affinity::host,
		context
	);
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

/// Write bytes into a new contiguous array in host memory of a context.
array make_array_of_bytes(
	const shape_type &extents,
	numerical_type type,
	const std::vector<unsigned char> &bytes,
	const execution_context &context
)
{
	auto result = make_host_array(extents, type, context);
	std::memcpy(
		get_host_data(array_ref(result)),
		bytes.data(),
		bytes.size()
	);
	return result;
}

template <typename T>
std::vector<unsigned char> to_bytes(const std::vector<T> &values)
{
	std::vector<unsigned char> result(values.size() * sizeof(T));
	std::memcpy(result.data(), values.data(), result.size());
	return result;
}

/// Take along the last axis on a context, the value and the indices given
/// by their bytes, and read back the bytes of the result.
std::vector<unsigned char> take_bytes(
	numerical_type type,
	const shape_type &value_extents,
	const std::vector<unsigned char> &value_bytes,
	const std::vector<std::int64_t> &indices,
	const execution_context &context
)
{
	const auto value =
		make_array_of_bytes(value_extents, type, value_bytes, context);
	const shape_type index_extents = { indices.size() };
	const auto positions = make_array_of_bytes(
		index_extents,
		numerical_type::int64,
		to_bytes(indices),
		context
	);
	const auto result = take_along_axis(value, positions, -1, context);
	return read_bytes(to_host_copy(result, context));
}

/// Every element type: take_along_axis admits any.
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

} // anonymous namespace

TEST_CASE(
	"take_along_axis should agree with the CPU exactly on every type, along "
	"every axis, wherever its operands lie",
	"[cuda][indexing]"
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
	// The axis last, first and in the middle; more indices than the line
	// has elements and fewer; batch axes broadcast both ways between the
	// value and the indices; and a line of one element.
	const std::vector<take_shapes> takes = {
		{ { 6, 9 }, { 6, 13 }, 1 },
		{ { 9, 6 }, { 4, 6 }, 0 },
		{ { 3, 7, 5 }, { 3, 11, 5 }, 1 },
		{ { 1, 7 }, { 5, 3 }, 1 },
		{ { 5, 7 }, { 1, 20 }, 1 },
		{ { 4, 1, 3 }, { 4, 6, 3 }, 1 },
		{ { 300 }, { 1000 }, 0 },
	};
	const auto types = make_every_type();

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		for (const auto &take : takes)
		{
			const auto test = make_take_case(type, take);
			const auto assignments =
				cuda::make_layout_sweep(test, make_span(device_memories));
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

TEST_CASE(
	"take_along_axis should agree with the CPU on a large array",
	"[cuda][indexing]"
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
	const std::vector<take_shapes> takes = {
		{ { 64, 50000 }, { 64, 50000 }, 1 },
		{ { 50000, 64 }, { 50000, 64 }, 0 },
	};
	const std::vector<numerical_type> types = {
		numerical_type::uint8,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::complex_float64,
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		for (const auto &take : takes)
		{
			const auto test = make_take_case(type, take);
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
	CHECK( compared > 0 );
}

TEST_CASE(
	"take_along_axis should give the bits of the CPU at the extreme indices, "
	"NaN payloads included",
	"[cuda][indexing]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	using limits = std::numeric_limits<std::int64_t>;
	const std::vector<std::int64_t> indices = {
		limits::min(), limits::min() + 1, limits::max(), limits::max() - 1,
		-6, -5, -1, 0, 4, 5, 6,
	};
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
			{ numerical_type::int64, to_bytes(float64_bits) },
		};
	const shape_type extents = { 5 };

	for (const auto &entry : values)
	{
		INFO( "type " << static_cast<int>(entry.first) );
		const auto expected = take_bytes(
			entry.first,
			extents,
			entry.second,
			indices,
			fixture.get_cpu_context()
		);
		const auto actual = take_bytes(
			entry.first,
			extents,
			entry.second,
			indices,
			fixture.get_context()
		);
		CHECK( actual == expected );
	}

	// A line of one element: every index takes it.
	const std::vector<std::uint32_t> one = { 0x7fc00123U };
	const auto expected = take_bytes(
		numerical_type::float32,
		{ 1 },
		to_bytes(one),
		indices,
		fixture.get_cpu_context()
	);
	CHECK( take_bytes(
		numerical_type::float32,
		{ 1 },
		to_bytes(one),
		indices,
		fixture.get_context()
	) == expected );
}
