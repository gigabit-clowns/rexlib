// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/indexing.hpp>

#include <rexlib/core/dispatch/dispatcher.hpp>
#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/dispatch/program_service.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/device_context.hpp>
#include <rexlib/core/hardware/device_index.hpp>
#include <rexlib/core/hardware/device_service.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_descriptor.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/service_catalog.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/functional/creation.hpp>

#include <cstddef>
#include <cstdint>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

/**
 * @brief An execution context on the CPU.
 */
class cpu_context
{
public:
	cpu_context()
	{
		const auto devices = m_catalog.get_service<device_service>();
		const auto programs = m_catalog.get_service<program_service>();
		const auto session =
			devices->create_device_session(device_index("cpu", 0));
		m_context = execution_context(
			device_context(session),
			make_eager_dispatcher(programs)
		);
	}

	const execution_context& get() const noexcept
	{
		return m_context;
	}

private:
	service_catalog m_catalog;
	execution_context m_context;
};

/**
 * @brief An array of the given extents, filled by a generator of doubles.
 */
template <typename T, typename Generator>
array make_filled(
	const execution_context &context,
	const extent_list_type &extents,
	Generator generator
)
{
	auto result = empty(
		array_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type_of<T>::value
		),
		memory_resource_affinity::device,
		context
	);
	std::size_t element_count = 1;
	for (const auto extent : extents)
	{
		element_count *= extent;
	}
	auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
	for (std::size_t i = 0; i < element_count; ++i)
	{
		data[i] = static_cast<T>(generator());
	}
	return result;
}

std::string describe(
	const char *verb,
	const char *type,
	const extent_list_type &extents,
	std::ptrdiff_t axis
)
{
	std::ostringstream oss;
	oss << verb << ", " << type << ",";
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	oss << ", axis " << axis;
	return oss.str();
}

/**
 * @brief Benchmark take_along_axis over tables of a million elements,
 * taking as many elements as the table holds from uniform random positions
 * along each of its axes.
 */
template <typename T>
void benchmark_tables(const char *type)
{
	const cpu_context context;
	const std::vector<extent_list_type> shapes = {
		{ 256, 4096 },
		{ 4096, 256 }
	};
	for (const auto &shape : shapes)
	{
		std::mt19937 engine(97);
		std::uniform_real_distribution<double> value(-1.0, 1.0);
		const auto values = make_filled<T>(
			context.get(),
			shape,
			[&] { return value(engine); }
		);

		for (std::size_t axis = 0; axis < shape.size(); ++axis)
		{
			std::uniform_int_distribution<std::int64_t> position(
				0,
				static_cast<std::int64_t>(shape[axis]) - 1
			);
			const auto indices = make_filled<std::int64_t>(
				context.get(),
				shape,
				[&] { return position(engine); }
			);
			const auto signed_axis = static_cast<std::ptrdiff_t>(axis);
			auto taken = take_along_axis(
				values,
				indices,
				signed_axis,
				context.get()
			);
			BENCHMARK(describe("take_along_axis", type, shape, signed_axis))
			{
				return take_along_axis(
					values,
					indices,
					signed_axis,
					context.get(),
					&taken
				);
			};
		}
	}
}

/**
 * @brief Benchmark take_along_axis taking whole rows: 1024 rows of twelve
 * elements out of 4096, for each of 256 batch elements.
 */
template <typename T>
void benchmark_rows(const char *type)
{
	const cpu_context context;
	const extent_list_type value_shape = { 4096, 12 };
	const extent_list_type index_shape = { 256, 1024, 1 };

	std::mt19937 engine(101);
	std::uniform_real_distribution<double> value(-1.0, 1.0);
	const auto values = make_filled<T>(
		context.get(),
		value_shape,
		[&] { return value(engine); }
	);
	std::uniform_int_distribution<std::int64_t> position(0, 4095);
	const auto indices = make_filled<std::int64_t>(
		context.get(),
		index_shape,
		[&] { return position(engine); }
	);

	auto taken = take_along_axis(values, indices, 1, context.get());
	BENCHMARK(describe("take_along_axis of rows", type, index_shape, 1))
	{
		return take_along_axis(values, indices, 1, context.get(), &taken);
	};
}

} // anonymous namespace

TEST_CASE(
	"take_along_axis over a table of a million elements",
	"[indexing][take_along_axis]"
)
{
	benchmark_tables<float>("float32");
	benchmark_tables<double>("float64");
}

TEST_CASE(
	"take_along_axis of rows of twelve elements",
	"[indexing][take_along_axis]"
)
{
	benchmark_rows<float>("float32");
	benchmark_rows<double>("float64");
}
