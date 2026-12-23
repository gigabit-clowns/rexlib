// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/indexing.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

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
 * @brief Benchmark take_along_axis over tables of a million elements,
 * taking as many elements as the table holds from uniform random positions
 * along each of its axes.
 */
template <typename T>
void benchmark_tables(const char *type)
{
	const auto context = make_benchmark_context();
	const std::vector<extent_list_type> shapes = {
		{ 256, 4096 },
		{ 4096, 256 }
	};
	for (const auto &shape : shapes)
	{
		std::mt19937 engine(97);
		std::uniform_real_distribution<double> value(-1.0, 1.0);
		const auto values = make_filled<T>(
			context,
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
				context,
				shape,
				[&] { return position(engine); }
			);
			const auto signed_axis = static_cast<std::ptrdiff_t>(axis);
			array taken;
			measure(describe("take_along_axis", type, shape, signed_axis), [&]
			{
				return take_along_axis(
					values,
					indices,
					signed_axis,
					context,
					&taken
				);
			});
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
	const auto context = make_benchmark_context();
	const extent_list_type value_shape = { 4096, 12 };
	const extent_list_type index_shape = { 256, 1024, 1 };

	std::mt19937 engine(101);
	std::uniform_real_distribution<double> value(-1.0, 1.0);
	const auto values = make_filled<T>(
		context,
		value_shape,
		[&] { return value(engine); }
	);
	std::uniform_int_distribution<std::int64_t> position(0, 4095);
	const auto indices = make_filled<std::int64_t>(
		context,
		index_shape,
		[&] { return position(engine); }
	);

	array taken;
	measure(describe("take_along_axis of rows", type, index_shape, 1), [&]
	{
		return take_along_axis(values, indices, 1, context, &taken);
	});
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
