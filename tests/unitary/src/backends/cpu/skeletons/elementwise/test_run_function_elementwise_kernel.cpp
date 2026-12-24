// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/elementwise/run_function_elementwise_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <algorithm>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib::cpu;

namespace
{

/// Write three times each argument, less one.
struct affine_run
{
	void operator()(
		double *results,
		const double *arguments,
		std::size_t count
	) const
	{
		for (std::size_t i = 0; i < count; ++i)
		{
			results[i] = 3 * arguments[i] - 1;
		}
	}
};

/// Write the sum and the difference of two arguments.
struct sum_and_difference_run
{
	void operator()(
		double *sums,
		double *differences,
		const double *left,
		const double *right,
		std::size_t count
	) const
	{
		for (std::size_t i = 0; i < count; ++i)
		{
			const auto x = left[i];
			const auto y = right[i];
			sums[i] = x + y;
			differences[i] = x - y;
		}
	}
};

std::vector<double> make_values(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = static_cast<double>(i * i % 101);
	}
	return values;
}

} // anonymous namespace

TEST_CASE(
	"run_function_elementwise_kernel should compute contiguous runs of any "
	"length",
	"[run_function_elementwise_kernel]"
)
{
	const auto count = GENERATE(as<std::size_t>(), 0, 1, 255, 256, 257, 700);
	const auto values = make_values(count);
	std::vector<double> results(count + 1, -7);

	const run_function_elementwise_kernel<affine_run> kernel{ affine_run() };
	kernel(
		std::make_tuple(results.data(), values.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		count
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		CHECK( results[i] == 3 * values[i] - 1 );
	}
	CHECK( results[count] == -7 );
}

TEST_CASE(
	"run_function_elementwise_kernel should read and write only what the "
	"strides reach",
	"[run_function_elementwise_kernel]"
)
{
	const std::size_t count = 300;
	const auto values = make_values(2 * count);
	std::vector<double> results(3 * count, -7);

	// The values backwards, two apart, into every third result.
	const run_function_elementwise_kernel<affine_run> kernel{ affine_run() };
	kernel(
		std::make_tuple(results.data(), values.data() + 2 * count - 1),
		std::make_tuple(std::ptrdiff_t(3), std::ptrdiff_t(-2)),
		count
	);

	for (std::size_t i = 0; i < results.size(); ++i)
	{
		const auto expected = i % 3 == 0
			? 3 * values[2 * count - 1 - 2 * (i / 3)] - 1
			: -7.0;
		CHECK( results[i] == expected );
	}
}

TEST_CASE(
	"run_function_elementwise_kernel should take several operands, each with "
	"a stride of its own",
	"[run_function_elementwise_kernel]"
)
{
	const std::size_t count = 300;
	const auto left = make_values(count);
	const double right = 5;
	std::vector<double> sums(count);
	std::vector<double> differences(2 * count, -7);

	const run_function_elementwise_kernel<sum_and_difference_run> kernel{
		sum_and_difference_run()
	};
	kernel(
		std::make_tuple(
			sums.data(),
			differences.data(),
			left.data(),
			&right
		),
		std::make_tuple(
			contiguous_stride_tag(),
			std::ptrdiff_t(2),
			contiguous_stride_tag(),
			broadcasting_stride_tag()
		),
		count
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		CHECK( sums[i] == left[i] + 5 );
		CHECK( differences[2 * i] == left[i] - 5 );
		CHECK( differences[2 * i + 1] == -7 );
	}
}

TEST_CASE(
	"run_function_elementwise_kernel should write an output over an input",
	"[run_function_elementwise_kernel]"
)
{
	const auto stride = GENERATE(as<std::ptrdiff_t>(), 1, 2);
	const std::size_t count = 300;
	const auto values = make_values(2 * count);
	auto operand = values;

	const run_function_elementwise_kernel<affine_run> kernel{ affine_run() };
	const double *input = operand.data();
	kernel(
		std::make_tuple(operand.data(), input),
		std::make_tuple(stride, stride),
		count
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		const auto position = i * static_cast<std::size_t>(stride);
		CHECK( operand[position] == 3 * values[position] - 1 );
	}
}
