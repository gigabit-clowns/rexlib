// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/functional/reduction.hpp>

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
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;
using axis_list_type = std::vector<std::ptrdiff_t>;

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
 * @brief A table of uniform random scores in [-20, 0].
 */
template <typename T>
array make_scores(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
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
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> score(-20.0, 0.0);
	for (std::size_t i = 0; i < element_count; ++i)
	{
		data[i] = static_cast<T>(score(engine));
	}
	return result;
}

std::string describe(
	const char *verb,
	const char *type,
	const extent_list_type &extents,
	const axis_list_type &axes
)
{
	std::ostringstream oss;
	oss << verb << ", " << type << ",";
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	oss << ", axes";
	for (const auto axis : axes)
	{
		oss << " " << axis;
	}
	return oss.str();
}

/**
 * @brief Benchmark logsumexp, and sum beside it, over tables of a million
 * scores reduced along their inner axis, their outer axis and both.
 */
template <typename T>
void benchmark_score_tables(const char *type)
{
	const cpu_context context;
	const std::vector<extent_list_type> shapes = {
		{ 256, 4096 },
		{ 4096, 256 }
	};
	const std::vector<axis_list_type> reductions = {
		{ 1 },
		{ 0 },
		{ 0, 1 }
	};
	for (const auto &shape : shapes)
	{
		const auto scores = make_scores<T>(context.get(), shape, 83);
		for (const auto &axes : reductions)
		{
			auto evidence = logsumexp(
				scores,
				make_span(axes),
				false,
				context.get()
			);
			BENCHMARK(describe("logsumexp", type, shape, axes))
			{
				return logsumexp(
					scores,
					make_span(axes),
					false,
					context.get(),
					&evidence
				);
			};

			auto total = sum(scores, make_span(axes), false, context.get());
			BENCHMARK(describe("sum", type, shape, axes))
			{
				return sum(
					scores,
					make_span(axes),
					false,
					context.get(),
					&total
				);
			};
		}
	}
}

std::string describe(
	const char *verb,
	const char *type,
	const extent_list_type &extents,
	std::ptrdiff_t axis
)
{
	return describe(verb, type, extents, axis_list_type{ axis });
}

/**
 * @brief Benchmark cumulative_sum over arrays along each of their axes.
 */
template <typename T>
void benchmark_cumulative_sums(
	const char *type,
	const std::vector<extent_list_type> &shapes
)
{
	const cpu_context context;
	for (const auto &shape : shapes)
	{
		const auto values = make_scores<T>(context.get(), shape, 89);
		const auto rank = static_cast<std::ptrdiff_t>(shape.size());
		for (std::ptrdiff_t axis = 0; axis < rank; ++axis)
		{
			auto partial = cumulative_sum(values, axis, context.get());
			BENCHMARK(describe("cumulative_sum", type, shape, axis))
			{
				return cumulative_sum(
					values,
					axis,
					context.get(),
					&partial
				);
			};
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"reductions of a table of a million scores",
	"[reduction][logsumexp]"
)
{
	benchmark_score_tables<float>("float32");
	benchmark_score_tables<double>("float64");
}

TEST_CASE(
	"cumulative sums of an array of a million elements",
	"[reduction][cumulative_sum]"
)
{
	const std::vector<extent_list_type> shapes = {
		{ 256, 4096 },
		{ 4096, 256 },
		{ 64, 128, 128 }
	};
	benchmark_cumulative_sums<float>("float32", shapes);
	benchmark_cumulative_sums<double>("float64", shapes);
}

TEST_CASE(
	"cumulative sums of a million elements in rows of few",
	"[reduction][cumulative_sum]"
)
{
	const std::vector<extent_list_type> shapes = {
		{ 16384, 64 },
		{ 65536, 16 },
		{ 262144, 4 },
		{ 524288, 2 }
	};
	benchmark_cumulative_sums<float>("float32", shapes);
	benchmark_cumulative_sums<double>("float64", shapes);
}
