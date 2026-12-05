// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/programs/power/softmax/softmax_map_kernel.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/numerical/load_store.hpp>

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <cmath>
#include <cstddef>
#include <limits>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinULP;

namespace
{

template <typename T>
std::vector<T> map_run(
	const softmax_map_kernel &kernel,
	const std::vector<T> &values
)
{
	std::vector<T> result(values.size(), T(-1.0F));
	kernel(
		std::make_tuple(result.data(), values.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		values.size()
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"softmax_map_kernel should divide the exponential relative to the "
	"largest element by the divisor",
	"[softmax_map_kernel]"
)
{
	const softmax_map_kernel kernel(3.0, 2.0);
	const auto lowest = -std::numeric_limits<double>::infinity();

	const auto doubles =
		map_run(kernel, std::vector<double>{ 3.0, 2.0, 0.5, lowest });
	CHECK( doubles[0] == 0.5 );
	CHECK_THAT( doubles[1], WithinULP(std::exp(-1.0) / 2.0, 1) );
	CHECK_THAT( doubles[2], WithinULP(std::exp(-2.5) / 2.0, 1) );
	CHECK( doubles[3] == 0.0 );

	const auto singles =
		map_run(kernel, std::vector<float>{ 3.0F, 2.0F, 0.5F });
	CHECK( singles[0] == 0.5F );
	CHECK_THAT( singles[1], WithinULP(std::exp(-1.0F) / 2.0F, 1) );
	CHECK_THAT( singles[2], WithinULP(std::exp(-2.5F) / 2.0F, 1) );
}

TEST_CASE(
	"softmax_map_kernel should map half precision in its computation type",
	"[softmax_map_kernel]"
)
{
	const softmax_map_kernel kernel(3.0, 2.0);

	const auto halves =
		map_run(kernel, std::vector<float16_t>{ 3.0F, 2.0F });

	float16_t expected{};
	store(&expected, std::exp(-1.0F) / 2.0F);
	CHECK( load(&halves[0]) == 0.5F );
	CHECK( load(&halves[1]) == load(&expected) );
}

TEST_CASE(
	"softmax_map_kernel should follow the strides of a run",
	"[softmax_map_kernel]"
)
{
	const softmax_map_kernel kernel(0.0, 1.0);
	const std::vector<double> values = { 0.0, 9.0, -1.0, 9.0, -2.0 };
	std::vector<double> result(3, -1.0);

	kernel(
		std::make_tuple(&result[2], values.data()),
		std::make_tuple(std::ptrdiff_t(-1), std::ptrdiff_t(2)),
		3
	);

	CHECK( result[2] == 1.0 );
	CHECK_THAT( result[1], WithinULP(std::exp(-1.0), 1) );
	CHECK_THAT( result[0], WithinULP(std::exp(-2.0), 1) );
}

TEST_CASE(
	"softmax_map_kernel should map a run onto itself",
	"[softmax_map_kernel]"
)
{
	const softmax_map_kernel kernel(1.0, 4.0);
	std::vector<double> values = { 1.0, 0.0, 1.0 };

	kernel(
		std::make_tuple(
			values.data(),
			static_cast<const double*>(values.data())
		),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		values.size()
	);

	CHECK( values[0] == 0.25 );
	CHECK_THAT( values[1], WithinULP(std::exp(-1.0) / 4.0, 1) );
	CHECK( values[2] == 0.25 );
}

TEST_CASE(
	"softmax_map_kernel should give not-a-numbers for a divisor that is "
	"one",
	"[softmax_map_kernel]"
)
{
	const softmax_map_kernel kernel(
		std::numeric_limits<double>::infinity(),
		std::numeric_limits<double>::quiet_NaN()
	);

	const auto result = map_run(
		kernel,
		std::vector<float>{ 1.0F, std::numeric_limits<float>::infinity() }
	);

	CHECK( std::isnan(result[0]) );
	CHECK( std::isnan(result[1]) );
}
