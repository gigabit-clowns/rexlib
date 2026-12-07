// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/sorting.hpp>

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
#include <initializer_list>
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
	std::ptrdiff_t axis,
	std::size_t count
)
{
	std::ostringstream oss;
	oss << verb << ", " << type << ",";
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	oss << ", axis " << axis << ", k " << count;
	return oss.str();
}

/**
 * @brief Benchmark top_k selecting the given number of elements along an
 * axis of an array.
 */
void benchmark_selection(
	const cpu_context &context,
	const char *verb,
	const char *type,
	const array &values,
	const extent_list_type &shape,
	std::ptrdiff_t axis,
	std::size_t count
)
{
	auto selected = top_k(values, count, axis, context.get());
	BENCHMARK(describe(verb, type, shape, axis, count))
	{
		return top_k(
			values,
			count,
			axis,
			context.get(),
			&selected.first,
			&selected.second
		);
	};
}

/**
 * @brief An array of the given extents, filled with uniform random values.
 */
template <typename T>
array make_random(
	const cpu_context &context,
	const extent_list_type &shape
)
{
	std::mt19937 engine(103);
	std::uniform_real_distribution<double> value(-1.0, 1.0);
	return make_filled<T>(
		context.get(),
		shape,
		[&] { return value(engine); }
	);
}

/**
 * @brief Benchmark top_k along the last axis of tables of a million
 * elements, selecting one element and 64.
 */
template <typename T>
void benchmark_tables(const char *type)
{
	const cpu_context context;
	const std::vector<extent_list_type> shapes = {
		{ 16, 65536 },
		{ 4096, 256 }
	};
	for (const auto &shape : shapes)
	{
		const auto values = make_random<T>(context, shape);
		for (const auto count : { std::size_t(1), std::size_t(64) })
		{
			benchmark_selection(
				context,
				"top_k",
				type,
				values,
				shape,
				1,
				count
			);
		}
	}
}

/**
 * @brief Benchmark top_k along each axis of a table of 65536 rows of 16
 * elements.
 */
template <typename T>
void benchmark_tall_table(const char *type)
{
	const cpu_context context;
	const extent_list_type shape = { 65536, 16 };
	const auto values = make_random<T>(context, shape);

	benchmark_selection(context, "top_k", type, values, shape, 0, 64);
	benchmark_selection(context, "top_k", type, values, shape, 1, 4);
}

} // anonymous namespace

TEST_CASE(
	"top_k along the last axis of a table of a million elements",
	"[sorting][top_k]"
)
{
	benchmark_tables<float>("float32");
	benchmark_tables<double>("float64");
}

TEST_CASE(
	"top_k of one line of a million elements",
	"[sorting][top_k]"
)
{
	const cpu_context context;
	const extent_list_type shape = { 1048576 };
	const auto values = make_random<float>(context, shape);

	benchmark_selection(context, "top_k", "float32", values, shape, 0, 64);
}

TEST_CASE(
	"top_k along each axis of a table of rows of sixteen elements",
	"[sorting][top_k]"
)
{
	benchmark_tall_table<float>("float32");
	benchmark_tall_table<double>("float64");
}

TEST_CASE(
	"top_k of ascending elements that are all kept",
	"[sorting][top_k]"
)
{
	const cpu_context context;
	const extent_list_type shape = { 16, 65536 };
	std::size_t position = 0;
	const auto values = make_filled<float>(
		context.get(),
		shape,
		[&] { return static_cast<double>(position++ % 65536); }
	);

	benchmark_selection(
		context,
		"top_k of ascending elements",
		"float32",
		values,
		shape,
		1,
		64
	);
}

TEST_CASE(
	"top_k selecting every element of the axis",
	"[sorting][top_k]"
)
{
	const cpu_context context;
	const extent_list_type shape = { 4096, 256 };
	const auto values = make_random<float>(context, shape);

	benchmark_selection(context, "top_k", "float32", values, shape, 1, 256);
}
