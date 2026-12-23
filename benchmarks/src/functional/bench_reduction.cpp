// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/reduction.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/span.hpp>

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
 * @brief A table of uniform random scores in [-20, 0].
 */
template <typename T>
array make_scores(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
)
{
	std::size_t element_count = 1;
	for (const auto extent : extents)
	{
		element_count *= extent;
	}
	std::vector<T> values(element_count);
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> score(-20.0, 0.0);
	for (std::size_t i = 0; i < element_count; ++i)
	{
		values[i] = static_cast<T>(score(engine));
	}
	return make_array(context, extents, values);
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
	const auto context = make_benchmark_context();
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
		const auto scores = make_scores<T>(context, shape, 83);
		for (const auto &axes : reductions)
		{
			array evidence;
			measure(describe("logsumexp", type, shape, axes), [&]
			{
				return logsumexp(
					scores,
					make_span(axes),
					false,
					context,
					&evidence
				);
			});

			array total;
			measure(describe("sum", type, shape, axes), [&]
			{
				return sum(
					scores,
					make_span(axes),
					false,
					context,
					&total
				);
			});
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
	const auto context = make_benchmark_context();
	for (const auto &shape : shapes)
	{
		const auto values = make_scores<T>(context, shape, 89);
		const auto rank = static_cast<std::ptrdiff_t>(shape.size());
		for (std::ptrdiff_t axis = 0; axis < rank; ++axis)
		{
			array partial;
			measure(describe("cumulative_sum", type, shape, axis), [&]
			{
				return cumulative_sum(
					values,
					axis,
					context,
					&partial
				);
			});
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
