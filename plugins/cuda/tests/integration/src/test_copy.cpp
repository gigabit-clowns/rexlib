// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "differential/check_agreement.hpp"
#include "differential/comparison_report.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/operand_placement.hpp"
#include "differential/output_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/tolerance.hpp"
#include "differential/value_domain.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <numeric>
#include <utility>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

/// Every memory an operand of copy may lie in.
const std::vector<placement_memory> every_memory = {
	placement_memory::device,
	placement_memory::host,
	placement_memory::foreign_host,
};

/// Make the case of a copy between two types, over values both types hold.
differential_case make_copy_case(
	numerical_type from,
	numerical_type to,
	const std::vector<std::size_t> &extents
)
{
	const auto domain = cuda::value_domain::make_type_range(from).intersect(
		cuda::value_domain::make_type_range(to)
	);
	return differential_case(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification(extents, to) },
		{ operand_specification(extents, from) },
		{ domain },
		{ cuda::tolerance() }
	);
}

/// The pairs of types whose copies sweep the layouts: one of each element
/// size copied to its own type, and conversions that widen an integer, narrow
/// a float and truncate a float to an integer.
std::vector<std::pair<numerical_type, numerical_type>> make_layout_pairs()
{
	return {
		{ numerical_type::uint8, numerical_type::uint8 },
		{ numerical_type::float16, numerical_type::float16 },
		{ numerical_type::int32, numerical_type::int32 },
		{ numerical_type::complex_float32, numerical_type::complex_float32 },
		{ numerical_type::complex_float64, numerical_type::complex_float64 },
		{ numerical_type::int32, numerical_type::float64 },
		{ numerical_type::float32, numerical_type::float16 },
		{ numerical_type::float64, numerical_type::int16 },
	};
}

/// Make a contiguous array in host memory.
array make_host_array(
	const std::vector<std::size_t> &extents,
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

/// Get the number of elements of an array's buffer, from its descriptor.
std::size_t count_elements(const array &arr)
{
	return arr.get_descriptor().get_layout().compute_element_count();
}

/// Write bytes that tell the elements apart, and are valid values of the
/// type, over every element of a contiguous array in host memory.
void write_pattern(array &arr)
{
	const auto type = arr.get_descriptor().get_data_type();
	const auto size = get_size(type) * count_elements(arr);
	auto *data = static_cast<unsigned char*>(get_host_data(array_ref(arr)));
	for (std::size_t i = 0; i < size; ++i)
	{
		data[i] = type == numerical_type::boolean ?
			static_cast<unsigned char>(i % 2) :
			static_cast<unsigned char>(i * 31 + 7);
	}
}

/// Read the bytes of a contiguous array in host memory.
std::vector<unsigned char> read_bytes(const array &arr)
{
	const auto size =
		get_size(arr.get_descriptor().get_data_type()) * count_elements(arr);
	const auto *data = static_cast<const unsigned char*>(
		get_host_data(const_array_ref(arr))
	);
	return std::vector<unsigned char>(data, data + size);
}

/// Copy an array into a new one of another type, on a context.
array copy_as(
	const array &source,
	numerical_type type,
	memory_resource_affinity affinity,
	const execution_context &context
)
{
	std::vector<std::size_t> extents;
	source.get_descriptor().get_layout().get_extents(extents);
	std::array<array, 1> result = {
		empty(
			make_contiguous_array_descriptor(make_span(extents), type),
			affinity,
			context
		)
	};
	const std::array<const_array_ref, 1> inputs = { const_array_ref(source) };
	execute(
		ops::copy_operation(),
		make_span(result),
		make_span(inputs),
		context
	);
	return std::move(result[0]);
}

/// Make CPU values of a type from double precision ones, through half
/// precision where the CPU does not convert them directly: complex half
/// precision converts only from half precision types.
array make_source(
	const array &seed,
	numerical_type type,
	const execution_context &cpu_context
)
{
	if (type == numerical_type::complex_float16)
	{
		const auto half = copy_as(
			seed,
			numerical_type::float16,
			memory_resource_affinity::host,
			cpu_context
		);
		return copy_as(half, type, memory_resource_affinity::host, cpu_context);
	}

	return copy_as(seed, type, memory_resource_affinity::host, cpu_context);
}

} // anonymous namespace

TEST_CASE(
	"copy should convert between every pair of types as the CPU does",
	"[cuda][copy]"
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
	const std::vector<std::size_t> extents = { 4, 3, 5 };
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (std::size_t from = 0; from < type_count; ++from)
	{
		for (std::size_t to = 0; to < type_count; ++to)
		{
			const auto test = make_copy_case(
				static_cast<numerical_type>(from),
				static_cast<numerical_type>(to),
				extents
			);
			// Contiguous, then in layouts that no coalescing merges.
			const std::vector<placement_assignment> assignments = {
				cuda::make_uniform_assignment(
					test,
					operand_placement(
						placement_layout::contiguous,
						placement_memory::device
					)
				),
				placement_assignment(
					{
						cuda::output_placement::make_placed(
							operand_placement(
								placement_layout::strided,
								placement_memory::device
							)
						)
					},
					{
						operand_placement(
							placement_layout::alternating,
							placement_memory::device
						)
					}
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
	"copy should agree with the CPU wherever its operands lie",
	"[cuda][copy]"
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
	const std::vector<std::vector<std::size_t>> shapes = {
		{},
		{ 0, 4 },
		{ 3, 5 },
		{ 4, 3, 5 },
	};
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto &pair : make_layout_pairs())
	{
		for (const auto &extents : shapes)
		{
			const auto test = make_copy_case(pair.first, pair.second, extents);
			const auto assignments =
				cuda::make_layout_sweep(test, make_span(every_memory));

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
	"copy should agree with the CPU on arrays that fill the grid and on axes "
	"beyond a kernel's",
	"[cuda][copy]"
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
	// More elements than the grid of a launch has threads, so that a thread
	// takes several; and more axes than a kernel walks, none of which merge
	// when they alternate, so that the host walks the rest.
	const std::vector<std::size_t> long_extents = { std::size_t(1) << 17 };
	const std::vector<std::size_t> deep_extents(17, 2);
	const std::vector<numerical_type> types = {
		numerical_type::uint8,
		numerical_type::float16,
		numerical_type::int32,
		numerical_type::complex_float32,
		numerical_type::complex_float64,
	};
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		const auto long_test = make_copy_case(type, type, long_extents);
		const std::vector<placement_assignment> long_assignments = {
			cuda::make_uniform_assignment(
				long_test,
				operand_placement(
					placement_layout::contiguous,
					placement_memory::device
				)
			),
			cuda::make_uniform_assignment(
				long_test,
				operand_placement(
					placement_layout::strided,
					placement_memory::device
				)
			),
		};
		compared += cuda::check_agreement(
			runner,
			long_test,
			make_span(long_assignments),
			seed
		);
		seed += long_assignments.size();

		const auto deep_test = make_copy_case(type, type, deep_extents);
		std::vector<placement_assignment> deep_assignments;
		for (const auto memory : every_memory)
		{
			deep_assignments.push_back(
				cuda::make_uniform_assignment(
					deep_test,
					operand_placement(placement_layout::alternating, memory)
				)
			);
		}
		compared += cuda::check_agreement(
			runner,
			deep_test,
			make_span(deep_assignments),
			seed
		);
		seed += deep_assignments.size();
	}

	CHECK( compared > 0 );
}

TEST_CASE(
	"copy should convert NaN and infinities between floating point types as "
	"the CPU does",
	"[cuda][copy]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const std::vector<numerical_type> floating = {
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float16,
		numerical_type::complex_float32,
		numerical_type::complex_float64,
	};
	const auto from = GENERATE_COPY(from_range(floating));
	INFO( "from " << to_string(from) );

	const std::vector<double> values = {
		std::numeric_limits<double>::quiet_NaN(),
		std::numeric_limits<double>::infinity(),
		-std::numeric_limits<double>::infinity(),
		-0.0,
		0.5,
	};
	auto seed = make_host_array(
		{ values.size() },
		numerical_type::float64,
		fixture.get_cpu_context()
	);
	std::memcpy(
		get_host_data(array_ref(seed)),
		values.data(),
		values.size() * sizeof(double)
	);
	const auto source = make_source(seed, from, fixture.get_cpu_context());
	auto on_device = to_device_copy(source, fixture.get_context());
	std::vector<std::size_t> positions(values.size());
	std::iota(positions.begin(), positions.end(), std::size_t(0));

	for (const auto to : floating)
	{
		INFO( "to " << to_string(to) );

		bool supported = true;
		std::vector<unsigned char> expected;
		try
		{
			expected = read_bytes(
				copy_as(
					source,
					to,
					memory_resource_affinity::host,
					fixture.get_cpu_context()
				)
			);
		}
		catch (const unsupported_operation_error&)
		{
			supported = false;
		}
		if (!supported)
		{
			continue;
		}

		auto converted = copy_as(
			on_device,
			to,
			memory_resource_affinity::device,
			fixture.get_context()
		);
		const auto actual = read_bytes(to_host(converted, fixture.get_context()));
		const cuda::comparison_report report(
			to,
			cuda::tolerance(),
			make_span(expected),
			make_span(actual),
			make_span(positions)
		);

		INFO( report.describe() );
		CHECK( report.agrees() );
	}
}

TEST_CASE(
	"copy should repeat a broadcast source",
	"[cuda][copy]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const bool on_device = GENERATE(false, true);
	INFO( (on_device ? "source on the device" : "pageable source") );

	auto row = make_host_array(
		{ 5 },
		numerical_type::uint16,
		fixture.get_cpu_context()
	);
	write_pattern(row);
	const auto source = on_device ?
		to_device_copy(row, fixture.get_context()) :
		row.share();

	const std::vector<std::size_t> extents = { 4, 5 };
	std::array<array, 1> outputs = {
		empty(
			make_contiguous_array_descriptor(
				make_span(extents),
				numerical_type::uint16
			),
			memory_resource_affinity::device,
			fixture.get_context()
		)
	};
	const std::array<const_array_ref, 1> inputs = { const_array_ref(source) };
	execute(
		ops::copy_operation(),
		make_span(outputs),
		make_span(inputs),
		fixture.get_context()
	);
	auto back = to_host(outputs[0], fixture.get_context());

	const auto values = read_bytes(row);
	std::vector<unsigned char> expected;
	for (std::size_t i = 0; i < 4; ++i)
	{
		expected.insert(expected.end(), values.begin(), values.end());
	}
	CHECK( read_bytes(back) == expected );
}

TEST_CASE(
	"to_device should wait for a CPU command still writing its source",
	"[cuda][copy]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	constexpr std::size_t count = 1 << 20;
	const std::vector<std::size_t> extents = { count };
	auto source = full(
		make_contiguous_array_descriptor(
			make_span(extents),
			numerical_type::int32
		),
		memory_resource_affinity::host,
		scalar_value(7),
		fixture.get_cpu_context()
	);
	auto on_device = to_device(source, fixture.get_context());
	auto back = to_host(on_device, fixture.get_context());

	const auto *data =
		static_cast<const std::int32_t*>(get_host_data(const_array_ref(back)));
	std::size_t wrong = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		wrong += data[i] != 7;
	}
	CHECK( wrong == 0 );
}

TEST_CASE(
	"copy should leave an array copied onto itself as it is",
	"[cuda][copy]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto values = make_host_array(
		{ 6, 7 },
		numerical_type::float32,
		fixture.get_cpu_context()
	);
	write_pattern(values);
	std::array<array, 1> outputs = {
		to_device_copy(values, fixture.get_context())
	};
	const std::array<const_array_ref, 1> inputs = {
		const_array_ref(outputs[0])
	};

	execute(
		ops::copy_operation(),
		make_span(outputs),
		make_span(inputs),
		fixture.get_context()
	);
	auto back = to_host(outputs[0], fixture.get_context());

	CHECK( read_bytes(back) == read_bytes(values) );
}
