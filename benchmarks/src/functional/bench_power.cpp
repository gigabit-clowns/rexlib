// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/arithmetic.hpp>
#include <rexlib/functional/power.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/span.hpp>

#include <complex>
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
 * @brief Benchmark softmax, and exp beside it, over tables of a million
 * scores normalised along their inner axis, their outer axis and both.
 */
template <typename T>
void benchmark_score_tables(const char *type)
{
	const auto context = make_benchmark_context();
	const std::vector<extent_list_type> shapes = {
		{ 256, 4096 },
		{ 4096, 256 }
	};
	const std::vector<axis_list_type> normalisations = {
		{ 1 },
		{ 0 },
		{ 0, 1 }
	};
	for (const auto &shape : shapes)
	{
		const auto scores = make_scores<T>(context, shape, 83);
		array weights;
		measure(describe("exp", type, shape, {}), [&]
		{
			return exp(scores, context, &weights);
		});

		for (const auto &axes : normalisations)
		{
			measure(describe("softmax", type, shape, axes), [&]
			{
				return softmax(
					scores,
					make_span(axes),
					context,
					&weights
				);
			});
		}
	}
}

/**
 * @brief Benchmark abs2 of a million complex elements, and the square of
 * abs beside it.
 */
template <typename T>
void benchmark_squared_modulus(const char *type)
{
	const auto context = make_benchmark_context();
	const extent_list_type extents = { 1024, 1024 };
	std::vector<std::complex<T>> values(extents[0] * extents[1]);
	std::mt19937 engine(89);
	std::uniform_real_distribution<double> part(-100.0, 100.0);
	for (auto &value : values)
	{
		const auto real = static_cast<T>(part(engine));
		const auto imag = static_cast<T>(part(engine));
		value = std::complex<T>(real, imag);
	}
	const auto x = make_array(context, extents, values);

	array power;
	measure(describe("abs2", type, extents, {}), [&]
	{
		return abs2(x, context, &power);
	});

	array magnitude;
	measure(describe("square of abs", type, extents, {}), [&]
	{
		abs(x, context, &magnitude);
		return square(magnitude, context, &power);
	});
}

} // anonymous namespace

TEST_CASE(
	"abs2 of a million complex elements",
	"[power][abs2]"
)
{
	benchmark_squared_modulus<float>("complex_float32");
	benchmark_squared_modulus<double>("complex_float64");
}

TEST_CASE(
	"softmax of a table of a million scores",
	"[power][softmax]"
)
{
	benchmark_score_tables<float>("float32");
	benchmark_score_tables<double>("float64");
}
