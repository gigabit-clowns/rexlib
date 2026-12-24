// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/skeletons/reduction/exponential_sum_run_kernel.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinRel;

namespace
{

struct sum_kernel
	: reducer_reduction_kernel<portable::logsumexp_reducer>
{
};

template <typename T>
using accumulator = portable::logsumexp_accumulator<T>;

/// The largest value and the sum of the other exponentials, in long double.
template <typename T>
accumulator<double> fold_reference(const std::vector<T> &values)
{
	const auto largest = std::max_element(values.begin(), values.end());
	long double sum = 0;
	for (auto it = values.begin(); it != values.end(); ++it)
	{
		if (it != largest)
		{
			sum += std::exp(
				static_cast<long double>(*it) -
				static_cast<long double>(*largest)
			);
		}
	}
	return { static_cast<double>(*largest), static_cast<double>(sum) };
}

/// Values of no order, spread over some units.
template <typename T>
std::vector<T> make_values(std::size_t count, std::size_t salt)
{
	std::vector<T> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto n = (i * 7919 + salt * 104729) % 1009;
		values[i] = static_cast<T>(n) / static_cast<T>(64) - T(20);
	}
	return values;
}

/// Fold a contiguous run after its first element.
template <typename T>
accumulator<T> fold_run(const std::vector<T> &values)
{
	const exponential_sum_run_kernel<sum_kernel, T> kernel;
	accumulator<T> result{};
	kernel.seed(result, &values[0]);
	kernel.combine_run(
		std::make_tuple(&result),
		std::make_tuple(values.data() + 1),
		std::make_tuple(contiguous_stride_tag()),
		values.size() - 1
	);
	return result;
}

/// The error of an exponential of T and of the difference it is taken of.
template <typename T>
double get_tolerance()
{
	return 40 * static_cast<double>(std::numeric_limits<T>::epsilon());
}

} // anonymous namespace

TEMPLATE_TEST_CASE(
	"exponential_sum_run_kernel should fold a run into its largest element "
	"and the sum of the other exponentials",
	"[exponential_sum_run_kernel]",
	float,
	double
)
{
	const auto count =
		GENERATE(as<std::size_t>(), 1, 2, 5, 16, 17, 128, 129, 130, 1000);
	const auto salt = GENERATE(as<std::size_t>(), 0, 1, 2);
	const auto values = make_values<TestType>(count, salt);

	const auto result = fold_run(values);

	const auto expected = fold_reference(values);
	CHECK( double(result.largest) == expected.largest );
	CHECK_THAT(
		result.sum,
		WithinRel(expected.sum, get_tolerance<TestType>())
	);
}

TEMPLATE_TEST_CASE(
	"exponential_sum_run_kernel should keep a sum far below one",
	"[exponential_sum_run_kernel]",
	float,
	double
)
{
	// The largest element first, last and in between.
	const auto position = GENERATE(as<std::size_t>(), 0, 1, 40, 199);
	std::vector<TestType> values(200, TestType(-60));
	values[position] = 0;

	const auto result = fold_run(values);

	CHECK( result.largest == 0 );
	CHECK_THAT(
		result.sum,
		WithinRel(199 * std::exp(-60.0), get_tolerance<TestType>())
	);
}

TEST_CASE(
	"exponential_sum_run_kernel should count every element equal to the "
	"largest",
	"[exponential_sum_run_kernel]"
)
{
	std::vector<double> values(300, 5.0);
	values[0] = 2.0;

	const auto result = fold_run(values);

	CHECK( result.largest == 5 );
	CHECK_THAT( result.sum, WithinRel(298 + std::exp(-3.0), 1e-14) );
}

TEST_CASE(
	"exponential_sum_run_kernel should follow the stride of a run of half "
	"precision",
	"[exponential_sum_run_kernel]"
)
{
	const auto values = make_values<float>(150, 3);
	std::vector<float16_t> stored(3 * values.size(), float16_t(30.0F));
	std::vector<float> rounded;
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		stored[stored.size() - 1 - 3 * i] = float16_t(values[i]);
		rounded.push_back(static_cast<float>(float16_t(values[i])));
	}

	const exponential_sum_run_kernel<sum_kernel, float> kernel;
	const float16_t *last = &stored.back();
	accumulator<float> result{};
	kernel.seed(result, last);
	kernel.combine_run(
		std::make_tuple(&result),
		std::make_tuple(last - 3),
		std::make_tuple(std::ptrdiff_t(-3)),
		values.size() - 1
	);

	const auto expected = fold_reference(rounded);
	CHECK( double(result.largest) == expected.largest );
	CHECK_THAT(
		result.sum,
		WithinRel(expected.sum, get_tolerance<float>())
	);
}

TEMPLATE_TEST_CASE(
	"exponential_sum_run_kernel should fold a strip into the accumulator of "
	"each output",
	"[exponential_sum_run_kernel]",
	float,
	double
)
{
	const auto width = GENERATE(as<std::size_t>(), 1, 3, 128, 200);
	const std::size_t count = 40;
	std::vector<std::vector<TestType>> columns;
	std::vector<TestType> values(2 * width * count, TestType(500));
	for (std::size_t j = 0; j < width; ++j)
	{
		columns.push_back(make_values<TestType>(count, j));
		for (std::size_t e = 0; e < count; ++e)
		{
			values[e * 2 * width + 2 * j] = columns[j][e];
		}
	}

	const exponential_sum_run_kernel<sum_kernel, TestType> kernel;
	std::vector<accumulator<TestType>> results(width);
	for (std::size_t j = 0; j < width; ++j)
	{
		kernel.seed(results[j], values.data() + 2 * j);
	}
	kernel.combine_strip(
		std::make_tuple(results.data()),
		std::make_tuple(
			static_cast<const TestType*>(values.data() + 2 * width)
		),
		std::make_tuple(std::ptrdiff_t(2)),
		std::make_tuple(static_cast<std::ptrdiff_t>(2 * width)),
		width,
		count - 1
	);

	for (std::size_t j = 0; j < width; ++j)
	{
		INFO( "output " << j );
		const auto expected = fold_reference(columns[j]);
		CHECK( double(results[j].largest) == expected.largest );
		CHECK_THAT(
			results[j].sum,
			WithinRel(expected.sum, get_tolerance<TestType>())
		);
	}
}

TEST_CASE(
	"exponential_sum_run_kernel should fold what is not finite as the "
	"reducer does",
	"[exponential_sum_run_kernel]"
)
{
	const auto infinity = std::numeric_limits<double>::infinity();
	const auto unordered = std::numeric_limits<double>::quiet_NaN();
	const auto values = GENERATE_COPY(
		std::vector<double>{ 1, infinity, 2 },
		std::vector<double>{ infinity, infinity, 2 },
		std::vector<double>{ -infinity, -infinity },
		std::vector<double>{ -infinity, 1, -infinity },
		std::vector<double>{ unordered, 1, 2 },
		std::vector<double>{ 1, unordered, 2 },
		std::vector<double>{ 1, 2, unordered, infinity }
	);

	const portable::logsumexp_reducer reducer;
	auto expected = reducer.lift<accumulator<double>>(values[0]);
	for (std::size_t i = 1; i < values.size(); ++i)
	{
		expected = reducer.accumulate(expected, values[i]);
	}

	// Both ways of folding give what the elements give one by one.
	const auto check = [&] (const accumulator<double> &result)
	{
		const auto value = reducer.finalize(result, values.size());
		const auto reference = reducer.finalize(expected, values.size());
		if (std::isnan(reference))
		{
			CHECK( std::isnan(value) );
		}
		else
		{
			CHECK( value == reference );
		}
	};
	check(fold_run(values));

	const exponential_sum_run_kernel<sum_kernel, double> kernel;
	accumulator<double> result{};
	kernel.seed(result, &values[0]);
	kernel.combine_strip(
		std::make_tuple(&result),
		std::make_tuple(values.data() + 1),
		std::make_tuple(contiguous_stride_tag()),
		std::make_tuple(std::ptrdiff_t(1)),
		1,
		values.size() - 1
	);
	check(result);
}
