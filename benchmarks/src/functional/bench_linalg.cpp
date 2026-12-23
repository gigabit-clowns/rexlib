// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/linalg.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

#include <complex>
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

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief An array of uniform random values in [-1, 1].
 */
template <typename T>
array make_random(
	const execution_context &context,
	const extent_list_type &extents,
	unsigned seed
)
{
	std::vector<T> values(count_of(extents));
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	for (std::size_t i = 0; i < count_of(extents); ++i)
	{
		values[i] = static_cast<T>(unit(engine));
	}
	return make_array(context, extents, values);
}

std::string describe(const extent_list_type &extents)
{
	std::ostringstream oss;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		oss << (i ? "x" : " ") << extents[i];
	}
	return oss.str();
}

/**
 * @brief Benchmark vecdot of one element type along the last axis, along
 * the first and against a vector broadcast along the batch.
 */
template <typename T>
void benchmark_vecdot(const execution_context &context, const char *name)
{
	struct contraction
	{
		extent_list_type left;
		extent_list_type right;
		std::ptrdiff_t axis = 0;
	};
	const std::vector<contraction> contractions = {
		{ { 4096, 256 }, { 4096, 256 }, -1 },
		{ { 256, 4096 }, { 256, 4096 }, 0 },
		{ { 4096, 256 }, { 256 }, -1 }
	};
	for (const auto &shapes : contractions)
	{
		const auto description = describe(shapes.left).substr(1) + " by" +
			describe(shapes.right) + " axis " + std::to_string(shapes.axis);
		// A section each, so that one contraction runs on its own.
		SECTION(description)
		{
			const auto left = make_random<T>(context, shapes.left, 73);
			const auto right = make_random<T>(context, shapes.right, 74);
			array result;
			measure(std::string("vecdot ") + name + " " + description, [&]
			{
				return vecdot(left, right, shapes.axis, context, &result);
			});
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"matrix products of many small, some medium and one large matrix",
	"[linalg]"
)
{
	const auto context = make_benchmark_context();
	const std::vector<extent_list_type> shapes = {
		{ 1024, 8, 8 },
		{ 64, 128, 128 },
		{ 512, 512 }
	};
	for (const auto &shape : shapes)
	{
		const auto left = make_random<double>(context, shape, 71);
		const auto right = make_random<double>(context, shape, 72);
		array result;
		measure("matmul" + describe(shape), [&]
		{
			return matmul(left, right, context, &result);
		});
	}
}

TEST_CASE(
	"vector dot products along the last axis, the first and against a "
	"broadcast vector",
	"[linalg]"
)
{
	const auto context = make_benchmark_context();
	SECTION("float32")
	{
		benchmark_vecdot<float>(context, "float32");
	}
	SECTION("float64")
	{
		benchmark_vecdot<double>(context, "float64");
	}
	SECTION("complex64")
	{
		benchmark_vecdot<std::complex<float>>(context, "complex64");
	}
	SECTION("int32")
	{
		benchmark_vecdot<std::int32_t>(context, "int32");
	}
}
