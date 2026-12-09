// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "test_fixture.hpp"
#include "test_views.hpp"

#include <rexlib/core/dispatch/execute.hpp>
#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_ref.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/ndarray/host_access.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/reshaping.hpp>
#include <rexlib/functional/transfer.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

using namespace rexlib;

namespace
{

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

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
	array result[] = {
		empty(cuda::make_descriptor(extents, type), affinity, context)
	};
	const const_array_ref inputs[] = { const_array_ref(source) };
	execute(
		ops::copy_operation(),
		make_span(result, 1),
		make_span(inputs, 1),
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

/// Whether half precision bits are a NaN.
bool is_half_nan(const unsigned char *bytes) noexcept
{
	std::uint16_t bits = 0;
	std::memcpy(&bits, bytes, sizeof(bits));
	return (bits & 0x7C00U) == 0x7C00U && (bits & 0x03FFU) != 0;
}

/// Whether a real floating point element is a NaN.
bool is_nan(numerical_type type, const unsigned char *bytes) noexcept
{
	switch (type)
	{
	case numerical_type::float16:
		return is_half_nan(bytes);
	case numerical_type::float32:
	{
		float value = 0;
		std::memcpy(&value, bytes, sizeof(value));
		return std::isnan(value);
	}
	case numerical_type::float64:
	{
		double value = 0;
		std::memcpy(&value, bytes, sizeof(value));
		return std::isnan(value);
	}
	default:
		return false;
	}
}

/// The type of each component of an element.
numerical_type get_component_type(numerical_type type) noexcept
{
	switch (type)
	{
	case numerical_type::complex_float16:
		return numerical_type::float16;
	case numerical_type::complex_float32:
		return numerical_type::float32;
	case numerical_type::complex_float64:
		return numerical_type::float64;
	default:
		return type;
	}
}

/// Count the elements that differ, a NaN matching any NaN.
std::size_t count_differences(
	numerical_type type,
	const std::vector<unsigned char> &actual,
	const std::vector<unsigned char> &expected
)
{
	REQUIRE( actual.size() == expected.size() );

	const auto component_type = get_component_type(type);
	const auto component_size = get_size(component_type);
	std::size_t result = 0;
	for (std::size_t i = 0; i < actual.size(); i += component_size)
	{
		const bool both_nan =
			is_nan(component_type, actual.data() + i) &&
			is_nan(component_type, expected.data() + i);
		const bool equal = std::memcmp(
			actual.data() + i,
			expected.data() + i,
			component_size
		) == 0;
		result += !(both_nan || equal);
	}

	return result;
}

/// The bytes of the elements a layout reaches in a buffer, in the order a
/// contiguous copy holds them.
std::vector<unsigned char> gather_bytes(
	const std::vector<unsigned char> &buffer,
	const strided_layout &layout,
	std::size_t element_size
)
{
	std::vector<unsigned char> result;
	for (const auto position : cuda::list_elements(layout))
	{
		const auto *element = buffer.data() + position * element_size;
		result.insert(result.end(), element, element + element_size);
	}

	return result;
}

} // anonymous namespace

TEST_CASE(
	"to_device and to_host should move every type from pageable and page "
	"locked memory",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto type = static_cast<numerical_type>(
		GENERATE(range(std::size_t(0), type_count))
	);
	const bool page_locked = GENERATE(false, true);
	INFO( to_string(type) );
	INFO( (page_locked ? "page locked" : "pageable") );
	const auto &source_context = page_locked ?
		fixture.get_context() :
		fixture.get_cpu_context();
	const auto element_size = get_size(type);

	for (auto &test : cuda::make_view_cases())
	{
		INFO( test.name );

		auto base = empty(
			cuda::make_descriptor(test.extents, type),
			memory_resource_affinity::host,
			source_context
		);
		write_pattern(base);
		auto view = test.make_view(base);

		auto on_device = to_device(view, fixture.get_context());
		auto back = to_host(on_device, fixture.get_context());

		CHECK(
			read_bytes(back) ==
			gather_bytes(
				read_bytes(base),
				view.get_descriptor().get_layout(),
				element_size
			)
		);
	}
}

TEST_CASE(
	"copy should write a view of pageable memory from the device",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto type = static_cast<numerical_type>(
		GENERATE(range(std::size_t(0), type_count))
	);
	INFO( to_string(type) );
	const auto element_size = get_size(type);

	for (auto &test : cuda::make_view_cases())
	{
		INFO( test.name );

		auto base = zeros(
			cuda::make_descriptor(test.extents, type),
			memory_resource_affinity::host,
			fixture.get_cpu_context()
		);
		const auto before = read_bytes(base);
		array outputs[] = { test.make_view(base) };

		std::vector<std::size_t> extents;
		outputs[0].get_descriptor().get_layout().get_extents(extents);
		auto source = empty(
			cuda::make_descriptor(extents, type),
			memory_resource_affinity::host,
			fixture.get_cpu_context()
		);
		write_pattern(source);
		auto on_device = to_device(source, fixture.get_context());

		const const_array_ref inputs[] = { const_array_ref(on_device) };
		execute(
			ops::copy_operation(),
			make_span(outputs, 1),
			make_span(inputs, 1),
			fixture.get_context()
		);

		// What the view reaches holds the source; the rest is untouched.
		const auto &layout = outputs[0].get_descriptor().get_layout();
		auto expected = before;
		const auto values = read_bytes(source);
		const auto positions = cuda::list_elements(layout);
		for (std::size_t i = 0; i < positions.size(); ++i)
		{
			std::memcpy(
				expected.data() + positions[i] * element_size,
				values.data() + i * element_size,
				element_size
			);
		}
		CHECK( read_bytes(base) == expected );
	}
}

TEST_CASE(
	"copy should convert as the CPU does, wherever its operands are",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto from = static_cast<numerical_type>(
		GENERATE(range(std::size_t(0), type_count))
	);
	INFO( "from " << to_string(from) );

	// Values that every type holds, so that no conversion is out of range.
	const auto seed = arange(
		0.0,
		120.0,
		0.75,
		numerical_type::float64,
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	const auto source = make_source(seed, from, fixture.get_cpu_context());
	auto on_device = to_device_copy(source, fixture.get_context());

	for (std::size_t to_index = 0; to_index < type_count; ++to_index)
	{
		const auto to = static_cast<numerical_type>(to_index);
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
			CHECK_THROWS_AS(
				copy_as(
					on_device,
					to,
					memory_resource_affinity::device,
					fixture.get_context()
				),
				unsupported_operation_error
			);
			continue;
		}

		// Within the device's memory.
		auto converted = copy_as(
			on_device,
			to,
			memory_resource_affinity::device,
			fixture.get_context()
		);
		auto back = to_host(converted, fixture.get_context());
		CHECK( count_differences(to, read_bytes(back), expected) == 0 );

		// From pageable memory into page locked memory.
		const auto staged = copy_as(
			source,
			to,
			memory_resource_affinity::host,
			fixture.get_context()
		);
		CHECK( count_differences(to, read_bytes(staged), expected) == 0 );
	}
}

TEST_CASE(
	"copy should convert NaN and infinities between floating point types as "
	"the CPU does",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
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
	auto seed = empty(
		cuda::make_descriptor({ values.size() }, numerical_type::float64),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	std::memcpy(
		get_host_data(array_ref(seed)),
		values.data(),
		values.size() * sizeof(double)
	);
	const auto source = make_source(seed, from, fixture.get_cpu_context());
	auto on_device = to_device_copy(source, fixture.get_context());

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
		auto back = to_host(converted, fixture.get_context());
		CHECK( count_differences(to, read_bytes(back), expected) == 0 );
	}
}

TEST_CASE(
	"copy should move between pageable arrays through a CUDA context",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const auto to = GENERATE(numerical_type::int32, numerical_type::float64);
	INFO( to_string(to) );

	auto base = empty(
		cuda::make_descriptor({ 3, 8 }, numerical_type::int32),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	write_pattern(base);
	const auto source = transpose(base);

	const auto expected = copy_as(
		source,
		to,
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	// Through the CUDA context, into pageable memory.
	array outputs[] = {
		empty(
			cuda::make_descriptor({ 8, 3 }, to),
			memory_resource_affinity::host,
			fixture.get_cpu_context()
		)
	};
	const const_array_ref inputs[] = { const_array_ref(source) };
	execute(
		ops::copy_operation(),
		make_span(outputs, 1),
		make_span(inputs, 1),
		fixture.get_context()
	);

	CHECK(
		count_differences(to, read_bytes(outputs[0]), read_bytes(expected)) == 0
	);
}

TEST_CASE(
	"copy should repeat a broadcast source",
	"[cuda][copy]"
)
{
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const bool on_device = GENERATE(false, true);
	INFO( (on_device ? "source on the device" : "pageable source") );

	auto row = empty(
		cuda::make_descriptor({ 5 }, numerical_type::uint16),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	write_pattern(row);
	const auto source = on_device ?
		to_device_copy(row, fixture.get_context()) :
		row.share();

	array outputs[] = {
		empty(
			cuda::make_descriptor({ 4, 5 }, numerical_type::uint16),
			memory_resource_affinity::device,
			fixture.get_context()
		)
	};
	const const_array_ref inputs[] = { const_array_ref(source) };
	execute(
		ops::copy_operation(),
		make_span(outputs, 1),
		make_span(inputs, 1),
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
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	constexpr std::size_t count = 1 << 20;
	auto source = full(
		cuda::make_descriptor({ count }, numerical_type::int32),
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
	cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	auto values = empty(
		cuda::make_descriptor({ 6, 7 }, numerical_type::float32),
		memory_resource_affinity::host,
		fixture.get_cpu_context()
	);
	write_pattern(values);
	array outputs[] = { to_device_copy(values, fixture.get_context()) };
	const const_array_ref inputs[] = { const_array_ref(outputs[0]) };

	execute(
		ops::copy_operation(),
		make_span(outputs, 1),
		make_span(inputs, 1),
		fixture.get_context()
	);
	auto back = to_host(outputs[0], fixture.get_context());

	CHECK( read_bytes(back) == read_bytes(values) );
}
