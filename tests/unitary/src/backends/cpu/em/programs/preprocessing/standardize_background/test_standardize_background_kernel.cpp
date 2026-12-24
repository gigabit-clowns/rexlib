// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

// editorconfig-checker-disable-next-line
#include <backends/cpu/em/programs/preprocessing/standardize_background/standardize_background_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/loops/indices/linear_index_run.hpp>
#include <backends/cpu/loops/indices/multidimensional_index.hpp>

#include <rexlib/backends/portable/random/standard_normal.hpp>

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using rexlib::portable::standard_normal;

namespace
{

/**
 * @brief A row of nine elements whose background is indices 0 to 2 and 6
 * to 8, kept within one standard deviation of the mean.
 */
standardize_background_kernel make_kernel()
{
	const std::array<std::size_t, 1> extents = {{ 9 }};
	return standardize_background_kernel(
		centred_ball(make_span(extents), 1),
		-1,
		1
	);
}

std::array<double, 2> fold(
	const background_moments_kernel &kernel,
	const std::vector<double> &row
)
{
	std::size_t count = 0;
	std::array<double, 2> sums = {{ 0, 0 }};
	const std::ptrdiff_t coordinate = 0;
	kernel.combine_run(
		std::make_tuple(&count, &sums[0], &sums[1]),
		std::make_tuple(row.data()),
		std::make_tuple(contiguous_stride_tag()),
		row.size(),
		multidimensional_index(1, 0).rebased(&coordinate)
	);

	std::array<double, 2> result = {{ 0, 0 }};
	kernel.finalize(
		&result[0],
		&result[1],
		count,
		sums[0],
		sums[1],
		row.size()
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"standardize_background_kernel should keep every finite background "
	"element in the first pass, and bound them in the second",
	"[standardize_background_kernel]"
)
{
	const auto kernel = make_kernel();
	const std::vector<double> row = { 1, 3, 1, 0, 0, 0, 3, 1, 23 };

	// The first pass takes 23 in: a mean of 5.33 and a deviation of 7.95.
	const auto first = fold(kernel.make_reduction(0, {{ 0, 1 }}), row);
	CHECK( first[0] > 5 );

	// Standardized with those, 23 lies above 1 and the rest within.
	const auto second = fold(kernel.make_reduction(1, first), row);
	CHECK( second[0] == 1.8 );
}

TEST_CASE(
	"standardize_background_kernel should make the map of an image from its "
	"statistics, its seed and its counter",
	"[standardize_background_kernel]"
)
{
	const auto kernel = make_kernel();
	const double value = 3;
	const std::uint64_t seed = 12;

	const auto map = kernel.make_map(
		{{ 1, 0.5 }},
		std::make_tuple(&value, &seed),
		40
	);

	const std::vector<double> values = { 3, 9 };
	std::vector<double> result(2, -1);
	map(
		std::make_tuple(result.data(), values.data()),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		2,
		linear_index_run<contiguous_stride_tag>(2, contiguous_stride_tag())
	);

	CHECK( result[0] == 1 );
	CHECK_THAT(
		result[1],
		Catch::Matchers::WithinULP(standard_normal(seed, 43), 8)
	);
}
