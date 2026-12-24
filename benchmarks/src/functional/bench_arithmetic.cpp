// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../fixtures/benchmark_context.hpp"
#include "../fixtures/make_array.hpp"
#include "../fixtures/measure.hpp"

#include <rexlib/functional/arithmetic.hpp>

#include <rexlib/core/dispatch/execution_context.hpp>
#include <rexlib/core/ndarray/array.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;

/**
 * @brief Convert a drawn magnitude and sign into an element.
 *
 * @tparam T The element type.
 * @param magnitude The magnitude, at least one.
 * @param negative Whether the element is negative.
 * @param tag Selects the element type.
 * @return T The element, never zero.
 */
template <typename T>
T make_element(double magnitude, bool negative, const T* /*tag*/)
{
	return static_cast<T>(negative ? -magnitude : magnitude);
}

template <typename T>
std::complex<T> make_element(
	double magnitude,
	bool negative,
	const std::complex<T>* /*tag*/
)
{
	return std::complex<T>(
		static_cast<T>(magnitude),
		static_cast<T>(negative ? -magnitude : magnitude)
	);
}

/**
 * @brief A square image of a million elements of either sign, none zero.
 */
template <typename T>
array make_operand(const execution_context &context, unsigned seed)
{
	const extent_list_type extents = { 1024, 1024 };
	std::vector<T> values(extents[0] * extents[1]);
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> magnitude(1.0, 100.0);
	std::bernoulli_distribution negative(0.5);
	const T *tag = nullptr;
	for (std::size_t i = 0; i < extents[0] * extents[1]; ++i)
	{
		const auto drawn = magnitude(engine);
		values[i] = make_element(drawn, negative(engine), tag);
	}
	return make_array(context, extents, values);
}

std::string describe(const char *verb, const char *type)
{
	return std::string(verb) + ", " + type + ", 1024x1024";
}

/**
 * @brief Benchmark add and abs over a million elements.
 */
template <typename T>
void benchmark_add_and_abs(const char *type)
{
	const auto context = make_benchmark_context();
	const auto x = make_operand<T>(context, 29);
	const auto y = make_operand<T>(context, 31);

	array sum;
	measure(describe("add", type), [&]
	{
		return add(x, y, context, &sum);
	});

	array magnitude;
	measure(describe("abs", type), [&]
	{
		return abs(x, context, &magnitude);
	});
}

/**
 * @brief Benchmark divmod over a million elements.
 */
template <typename T>
void benchmark_divmod(const char *type)
{
	const auto context = make_benchmark_context();
	const auto x = make_operand<T>(context, 37);
	const auto y = make_operand<T>(context, 41);

	std::pair<array, array> results;
	measure(describe("divmod", type), [&]() -> const std::pair<array, array>&
	{
		results = divmod(
			x,
			y,
			context,
			&results.first,
			&results.second
		);
		return results;
	});
}

/**
 * @brief Benchmark multiply and divide over a million elements.
 *
 * @tparam T The element type of the first operand and of the result.
 * @tparam U That of the second operand.
 */
template <typename T, typename U = T>
void benchmark_multiply_and_divide(const char *type)
{
	const auto context = make_benchmark_context();
	const auto x = make_operand<T>(context, 43);
	const auto y = make_operand<U>(context, 47);

	array product;
	measure(describe("multiply", type), [&]
	{
		return multiply(x, y, context, &product);
	});

	array quotient;
	measure(describe("divide", type), [&]
	{
		return divide(x, y, context, &quotient);
	});
}

} // anonymous namespace

TEST_CASE(
	"add and abs of a million elements",
	"[arithmetic][add][abs]"
)
{
	benchmark_add_and_abs<std::int32_t>("int32");
	benchmark_add_and_abs<float>("float32");
	benchmark_add_and_abs<std::complex<float>>("complex_float32");
}

TEST_CASE(
	"divmod of a million elements",
	"[arithmetic][divmod]"
)
{
	benchmark_divmod<std::int32_t>("int32");
	benchmark_divmod<float>("float32");
}

TEST_CASE(
	"multiply and divide of a million elements",
	"[arithmetic][multiply][divide]"
)
{
	using complex_type = std::complex<float>;

	benchmark_multiply_and_divide<float>("float32");
	benchmark_multiply_and_divide<complex_type>("complex_float32");
	benchmark_multiply_and_divide<complex_type, float>(
		"complex_float32 by float32"
	);
}
