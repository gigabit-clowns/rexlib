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
#include <rexlib/functional/sorting.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/parameters/axis_element_count.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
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

/// Every type top_k admits: any but a complex one.
std::vector<numerical_type> make_admitted_types()
{
	std::vector<numerical_type> result;
	for (std::size_t index = 0;
		index < static_cast<std::size_t>(numerical_type::count); ++index)
	{
		const auto type = static_cast<numerical_type>(index);
		if (get_category(type) != numerical_type_category::complex)
		{
			result.push_back(type);
		}
	}
	return result;
}

/// A selection along one axis of an input, its values compared bit for
/// bit, NaNs aside, and its indices exactly.
differential_case make_top_k_case(
	numerical_type type,
	const shape_type &extents,
	std::size_t axis,
	std::size_t kept,
	cuda::value_domain domain
)
{
	return differential_case(
		std::make_shared<ops::top_k_operation>(
			ops::axis_element_count(ops::axis_list{ axis }, kept)
		),
		{ operand_specification(extents, type) },
		{ std::move(domain) },
		{ cuda::tolerance(), cuda::tolerance() }
	);
}

/// Few whole numbers, so that many elements tie, within a type.
cuda::value_domain make_tied_domain(numerical_type type)
{
	return cuda::value_domain::make_whole_numbers(-3, 3).intersect(
		cuda::value_domain::make_type_range(type)
	);
}

/// The assignment of every operand in a layout, in device memory.
placement_assignment place_uniformly(
	const differential_case &test,
	placement_layout layout
)
{
	return cuda::make_uniform_assignment(
		test,
		operand_placement(layout, placement_memory::device)
	);
}

/// A selection of a small array, which a regime of the plan takes.
struct small_selection
{
	shape_type extents;
	std::size_t axis;
	std::size_t kept;
};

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

/// An input given by its bytes, contiguous, of one element type.
struct raw_input
{
	std::string name;
	numerical_type type;
	shape_type extents;
	std::vector<unsigned char> bytes;
};

/// Select from an input given by its bytes on a context, and read back the
/// bytes of the values and of the indices.
std::pair<std::vector<unsigned char>, std::vector<unsigned char>>
select_bytes(
	const raw_input &input,
	std::size_t kept,
	std::ptrdiff_t axis,
	const execution_context &context
)
{
	auto source = make_host_array(input.extents, input.type, context);
	std::memcpy(
		get_host_data(array_ref(source)),
		input.bytes.data(),
		input.bytes.size()
	);
	const auto selection = top_k(source, kept, axis, context);
	return std::make_pair(
		read_bytes(to_host_copy(selection.first, context)),
		read_bytes(to_host_copy(selection.second, context))
	);
}

template <typename T>
std::vector<unsigned char> to_bytes(const std::vector<T> &values)
{
	std::vector<unsigned char> result(values.size() * sizeof(T));
	std::memcpy(result.data(), values.data(), result.size());
	return result;
}

/// The bits of a value, read as another type of the same size.
template <typename To, typename From>
To reinterpret_bits(From value)
{
	static_assert(sizeof(To) == sizeof(From), "Sizes must match.");
	To result;
	std::memcpy(&result, &value, sizeof(result));
	return result;
}

/// Elements of float32 whose ranks are given by their positions only: NaNs
/// of distinct payloads and both signs, quiet and signalling, among
/// numbers that tie, zeros of both signs and infinities.
raw_input make_float32_nans(std::size_t length)
{
	const std::vector<std::uint32_t> specials = {
		0x7fc00000U, 0xffc00000U, 0x7fc00001U, 0x7f800001U,
		0xff800123U, 0x7fbfffffU, 0x80000000U, 0x00000000U,
		0x7f800000U, 0xff800000U, 0x00000001U, 0x80000001U,
	};
	std::vector<std::uint32_t> bits(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		bits[i] = i % 7 == 3
			? specials[(i / 7) % specials.size()]
			: reinterpret_bits<std::uint32_t>(static_cast<float>(i % 5));
	}
	return { "float32 NaNs", numerical_type::float32, { length },
		to_bytes(bits) };
}

/// As make_float32_nans, in double precision.
raw_input make_float64_nans(std::size_t length)
{
	const std::vector<std::uint64_t> specials = {
		0x7ff8000000000000ULL, 0xfff8000000000000ULL, 0x7ff8000000000001ULL,
		0x7ff0000000000001ULL, 0xfff0000000012345ULL, 0x8000000000000000ULL,
		0x0000000000000000ULL, 0x7ff0000000000000ULL, 0x0000000000000001ULL,
	};
	std::vector<std::uint64_t> bits(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		bits[i] = i % 5 == 2
			? specials[(i / 5) % specials.size()]
			: reinterpret_bits<std::uint64_t>(static_cast<double>(i % 3));
	}
	return { "float64 NaNs", numerical_type::float64, { length },
		to_bytes(bits) };
}

/// As make_float32_nans, in half precision.
raw_input make_float16_nans(std::size_t length)
{
	const std::vector<std::uint16_t> specials = {
		0x7e00U, 0xfe00U, 0x7e01U, 0x7c01U, 0xfc23U, 0x7dffU,
		0x8000U, 0x0000U, 0x7c00U, 0xfc00U, 0x0001U, 0x8001U,
	};
	const std::vector<std::uint16_t> numbers = {
		0x0000U, 0x3c00U, 0x4000U, 0x4200U,
	};
	std::vector<std::uint16_t> bits(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		bits[i] = i % 3 == 1
			? specials[(i / 3) % specials.size()]
			: numbers[i % numbers.size()];
	}
	return { "float16 NaNs", numerical_type::float16, { length },
		to_bytes(bits) };
}

/// float32 elements in ascending order: each element ranks before every
/// one before it.
raw_input make_ascending(std::size_t lines, std::size_t length)
{
	std::vector<float> values(lines * length);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		values[i] = static_cast<float>(i % length);
	}
	return { "ascending", numerical_type::float32, { lines, length },
		to_bytes(values) };
}

/// float32 elements in descending order.
raw_input make_descending(std::size_t lines, std::size_t length)
{
	std::vector<float> values(lines * length);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		values[i] = -static_cast<float>(i % length);
	}
	return { "descending", numerical_type::float32, { lines, length },
		to_bytes(values) };
}

/// int32 elements that all tie, which only their positions rank.
raw_input make_equal(std::size_t lines, std::size_t length)
{
	const std::vector<std::int32_t> values(lines * length, 7);
	return { "equal", numerical_type::int32, { lines, length },
		to_bytes(values) };
}

/// float32 elements below the normal range, which tie with zero only if
/// they are flushed.
raw_input make_subnormals(std::size_t length)
{
	std::vector<std::uint32_t> bits(length);
	for (std::size_t i = 0; i < length; ++i)
	{
		bits[i] = i % 4 == 0 ? 0U : static_cast<std::uint32_t>(i % 9);
	}
	return { "subnormals", numerical_type::float32, { length },
		to_bytes(bits) };
}

} // anonymous namespace

TEST_CASE(
	"top_k should agree with the CPU exactly on every type, in every regime, "
	"wherever its operands lie",
	"[cuda][sorting]"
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
	// A warp a line, a block a line, and sorting; along an inner and an
	// outer axis, and keeping one, a few or every element.
	const std::vector<small_selection> selections = {
		{ { 50, 20 }, 1, 5 },
		{ { 6, 40 }, 1, 3 },
		{ { 40, 6 }, 0, 1 },
		{ { 3, 4, 50 }, 2, 50 },
		{ { 3, 1000 }, 1, 10 },
		{ { 700, 3 }, 0, 700 },
		{ { 2, 1500 }, 1, 1100 },
		{ { 1300, 2 }, 0, 1300 },
	};
	const auto types = make_admitted_types();
	REQUIRE( types.size() == 13 );

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		for (const auto &selection : selections)
		{
			const auto test = make_top_k_case(
				type,
				selection.extents,
				selection.axis,
				selection.kept,
				make_tied_domain(type)
			);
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
	"top_k should agree with the CPU on notable values",
	"[cuda][sorting]"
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
	const std::vector<small_selection> selections = {
		{ { 4, 60 }, 1, 20 },
		{ { 2, 3000 }, 1, 100 },
		{ { 2, 3000 }, 1, 1500 },
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : make_admitted_types())
	{
		for (const auto &selection : selections)
		{
			const auto test = make_top_k_case(
				type,
				selection.extents,
				selection.axis,
				selection.kept,
				cuda::value_domain::make_notable()
			);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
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
	"top_k should agree with the CPU on large arrays, over passes that "
	"merge the runs of partitions",
	"[cuda][sorting]"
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
	const std::size_t long_line = std::size_t(1) << 20;
	const std::vector<small_selection> selections = {
		{ { long_line }, 0, 1 },
		{ { long_line }, 0, 64 },
		{ { long_line }, 0, 256 },
		{ { long_line }, 0, 257 },
		{ { long_line }, 0, 1024 },
		{ { long_line }, 0, 1025 },
		{ { 4, 300000 }, 1, 64 },
		{ { 100000, 64 }, 0, 8 },
		{ { std::size_t(1) << 23 }, 0, 1024 },
	};
	const std::vector<numerical_type> types = {
		numerical_type::uint8,
		numerical_type::int32,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
	};

	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		for (const auto &selection : selections)
		{
			const auto domain = cuda::value_domain::make_whole_numbers(
				-100,
				100
			).intersect(cuda::value_domain::make_type_range(type));
			const auto test = make_top_k_case(
				type,
				selection.extents,
				selection.axis,
				selection.kept,
				domain
			);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, placement_layout::contiguous),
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
	"top_k should give the bits of the CPU's values and indices, NaN "
	"payloads, ascending, descending and tied inputs included",
	"[cuda][sorting]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const std::size_t long_line = std::size_t(1) << 17;
	const std::vector<std::pair<raw_input, std::vector<std::size_t>>> cases = {
		{ make_float32_nans(200), { 1, 30, 200 } },
		{ make_float32_nans(long_line), { 1, 64, 1024, 1500 } },
		{ make_float64_nans(long_line), { 64, 1500 } },
		{ make_float16_nans(200), { 50 } },
		{ make_float16_nans(long_line), { 64, 1500 } },
		{ make_ascending(3, 50000), { 1, 256, 257, 1000, 1025 } },
		{ make_descending(3, 50000), { 1000, 1025 } },
		{ make_equal(2, 100000), { 64, 1024, 2000 } },
		{ make_equal(16, 100), { 7 } },
		{ make_subnormals(long_line), { 64 } },
	};

	for (const auto &entry : cases)
	{
		const auto &input = entry.first;
		for (const auto kept : entry.second)
		{
			INFO( input.name << ", k = " << kept );
			const auto expected =
				select_bytes(input, kept, -1, fixture.get_cpu_context());
			const auto actual =
				select_bytes(input, kept, -1, fixture.get_context());
			CHECK( actual.first == expected.first );
			CHECK( actual.second == expected.second );
		}
	}
}
