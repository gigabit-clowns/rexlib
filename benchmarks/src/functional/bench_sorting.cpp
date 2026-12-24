// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/sorting.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

#include <cstddef>
#include <initializer_list>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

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
	std::size_t element_count = 1;
	for (const auto extent : extents)
	{
		element_count *= extent;
	}
	std::vector<T> values(element_count);
	for (std::size_t i = 0; i < element_count; ++i)
	{
		values[i] = static_cast<T>(generator());
	}
	return make_array(context, extents, values);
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
 * @brief Benchmark top_k selecting the given number of elements along an
 * axis of an array.
 */
void benchmark_selection(
	const execution_context &context,
	const char *verb,
	const char *type,
	const array &values,
	const extent_list_type &shape,
	std::ptrdiff_t axis,
	std::size_t count
)
{
	std::pair<array, array> selected;
	const auto label =
		describe(verb, type, shape, axis) + ", k " + std::to_string(count);
	measure(label, [&]() -> const std::pair<array, array>&
	{
		selected = top_k(
			values,
			count,
			axis,
			context,
			&selected.first,
			&selected.second
		);
		return selected;
	});
}

/**
 * @brief Benchmark sort and argsort along an axis of an array.
 */
void benchmark_sorts(
	const execution_context &context,
	const char *type,
	const array &values,
	const extent_list_type &shape,
	std::ptrdiff_t axis
)
{
	array sorted;
	measure(describe("sort", type, shape, axis), [&]() -> const array&
	{
		sorted = sort(values, axis, context, &sorted);
		return sorted;
	});

	array indices;
	measure(
		describe("argsort", type, shape, axis),
		[&]() -> const array&
		{
			indices = argsort(values, axis, context, &indices);
			return indices;
		}
	);
}

/**
 * @brief An array of the given extents, filled with uniform random values.
 */
template <typename T>
array make_random(
	const execution_context &context,
	const extent_list_type &shape
)
{
	std::mt19937 engine(103);
	std::uniform_real_distribution<double> value(-1.0, 1.0);
	return make_filled<T>(
		context,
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
	const auto context = make_benchmark_context();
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
	const auto context = make_benchmark_context();
	const extent_list_type shape = { 65536, 16 };
	const auto values = make_random<T>(context, shape);

	benchmark_selection(context, "top_k", type, values, shape, 0, 64);
	benchmark_selection(context, "top_k", type, values, shape, 1, 4);
}

/**
 * @brief Benchmark sort and argsort of a million elements in few long lines
 * and in many short ones, along each axis of the tables.
 */
template <typename T>
void benchmark_sorts_of_tables(const char *type)
{
	const auto context = make_benchmark_context();
	const std::vector<extent_list_type> shapes = {
		{ 16, 65536 },
		{ 1024, 1024 },
		{ 65536, 16 }
	};
	for (const auto &shape : shapes)
	{
		const auto values = make_random<T>(context, shape);
		benchmark_sorts(context, type, values, shape, 0);
		benchmark_sorts(context, type, values, shape, 1);
	}
}

} // anonymous namespace

TEST_CASE(
	"sort and argsort along each axis of a table of a million elements",
	"[sorting][sort]"
)
{
	benchmark_sorts_of_tables<float>("float32");
	benchmark_sorts_of_tables<double>("float64");
}

TEST_CASE(
	"sort and argsort of one line of a million elements",
	"[sorting][sort]"
)
{
	const auto context = make_benchmark_context();
	const extent_list_type shape = { 1048576 };
	const auto values = make_random<float>(context, shape);
	double position = 0;
	const auto ascending =
		make_filled<float>(context, shape, [&] { return position++; });

	benchmark_sorts(context, "float32", values, shape, 0);
	benchmark_sorts(context, "ascending float32", ascending, shape, 0);
}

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
	const auto context = make_benchmark_context();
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
	const auto context = make_benchmark_context();
	const extent_list_type shape = { 16, 65536 };
	std::size_t position = 0;
	const auto values = make_filled<float>(
		context,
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
	const auto context = make_benchmark_context();
	const extent_list_type shape = { 4096, 256 };
	const auto values = make_random<float>(context, shape);

	benchmark_selection(context, "top_k", "float32", values, shape, 1, 256);
}
