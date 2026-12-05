// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/programs/power/softmax/softmax_kernel.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <cmath>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib::cpu;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"softmax_kernel should reduce in one pass to the largest element and "
	"the sum, and map with them",
	"[softmax_kernel]"
)
{
	const softmax_kernel kernel;
	const std::vector<float> row = { 100001.0F, 100003.0F, 100002.0F };

	REQUIRE( softmax_kernel::pass_count == 1 );
	const auto reduction = kernel.make_reduction(0, {{ 0.0, 0.0 }});
	float largest = 0.0F;
	double sum = 0.0;
	reduction.seed(largest, sum, &row[0]);
	reduction.combine_run(
		std::make_tuple(&largest, &sum),
		std::make_tuple(&row[1]),
		std::make_tuple(contiguous_stride_tag()),
		row.size() - 1
	);
	softmax_kernel::statistics_type statistics = {{ 0.0, 0.0 }};
	reduction.finalize(
		&statistics[0],
		&statistics[1],
		largest,
		sum,
		row.size()
	);

	const auto total = 1.0 + std::exp(-2.0) + std::exp(-1.0);
	CHECK( statistics[0] == 100003.0 );
	CHECK_THAT( statistics[1], WithinRel(total, 1.0e-6) );

	const auto map = kernel.make_map(statistics, std::make_tuple(row.data()));
	std::vector<float> result(row.size(), -1.0F);
	map(
		std::make_tuple(result.data(), row.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		row.size()
	);

	CHECK_THAT( result[0], WithinRel(std::exp(-2.0) / total, 1.0e-6) );
	CHECK_THAT( result[1], WithinRel(1.0 / total, 1.0e-6) );
	CHECK_THAT( result[2], WithinRel(std::exp(-1.0) / total, 1.0e-6) );
	CHECK_THAT(
		static_cast<double>(result[0]) + result[1] + result[2],
		WithinRel(1.0, 1.0e-6)
	);
}
