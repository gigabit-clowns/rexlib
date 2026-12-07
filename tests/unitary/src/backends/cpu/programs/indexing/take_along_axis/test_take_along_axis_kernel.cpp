// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/programs/indexing/take_along_axis/take_along_axis_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// Take the elements of one contiguous line at contiguous positions.
template <typename T>
std::vector<T> take(
	const std::vector<T> &line,
	const std::vector<std::int64_t> &positions
)
{
	std::vector<T> result(positions.size());
	const take_along_axis_kernel kernel(1, line.size());
	kernel(
		std::make_tuple(result.data(), line.data(), positions.data()),
		std::make_tuple(
			contiguous_stride_tag(),
			broadcasting_stride_tag(),
			contiguous_stride_tag()
		),
		positions.size()
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"take_along_axis_kernel should take the elements at the positions",
	"[take_along_axis_kernel]"
)
{
	const std::vector<double> line = { 10.0, 11.0, 12.0, 13.0 };

	CHECK(
		take(line, { 3, 0, 0, 2, 1 }) ==
		std::vector<double>{ 13.0, 10.0, 10.0, 12.0, 11.0 }
	);
	CHECK( take(line, {}).empty() );
}

TEST_CASE(
	"take_along_axis_kernel should count a negative position from the end",
	"[take_along_axis_kernel]"
)
{
	const std::vector<std::int32_t> line = { 10, 11, 12, 13 };

	CHECK(
		take(line, { -1, -2, -3, -4 }) ==
		std::vector<std::int32_t>{ 13, 12, 11, 10 }
	);
}

TEST_CASE(
	"take_along_axis_kernel should take the nearest end for a position "
	"outside the line",
	"[take_along_axis_kernel]"
)
{
	const std::vector<std::int32_t> line = { 10, 11, 12, 13 };
	const auto lowest = std::numeric_limits<std::int64_t>::min();
	const auto highest = std::numeric_limits<std::int64_t>::max();

	CHECK(
		take(line, { 4, 5, highest, -5, -6, lowest }) ==
		std::vector<std::int32_t>{ 13, 13, 13, 10, 10, 10 }
	);
}

TEST_CASE(
	"take_along_axis_kernel should take the only element of a line of one "
	"for every position",
	"[take_along_axis_kernel]"
)
{
	const std::vector<float> line = { 7.0F };

	CHECK(
		take(line, { 0, 1, -1, -2, 9 }) ==
		std::vector<float>(5, 7.0F)
	);
}

TEST_CASE(
	"take_along_axis_kernel should copy elements of any type",
	"[take_along_axis_kernel]"
)
{
	using complex_type = std::complex<float>;
	const std::vector<complex_type> line = {
		complex_type(1.0F, 2.0F),
		complex_type(3.0F, 4.0F)
	};

	CHECK(
		take(line, { 1, 0 }) ==
		std::vector<complex_type>{
			complex_type(3.0F, 4.0F),
			complex_type(1.0F, 2.0F)
		}
	);
}

TEST_CASE(
	"take_along_axis_kernel should step the result and the positions by "
	"their strides, and a line by its own",
	"[take_along_axis_kernel]"
)
{
	// The line is read backwards from its last element.
	const std::vector<double> line = { 13.0, -1.0, 12.0, -1.0, 11.0 };
	const std::vector<std::int64_t> positions = { 0, 99, 2, 99, -1 };
	std::vector<double> result(6, 0.0);

	const take_along_axis_kernel kernel(-2, 3);
	kernel(
		std::make_tuple(result.data(), line.data() + 4, positions.data()),
		std::make_tuple(
			std::ptrdiff_t(2),
			broadcasting_stride_tag(),
			std::ptrdiff_t(2)
		),
		3
	);

	CHECK(
		result == std::vector<double>{ 11.0, 0.0, 13.0, 0.0, 13.0, 0.0 }
	);
}

TEST_CASE(
	"take_along_axis_kernel should take every element of a run from the "
	"line that starts beside it",
	"[take_along_axis_kernel]"
)
{
	// Three lines of two values lie as the columns of two rows, and one
	// position serves the three.
	const std::vector<std::int32_t> columns = { 10, 20, 30, 11, 21, 31 };
	const std::int64_t position = 1;
	std::vector<std::int32_t> result(3, 0);

	const take_along_axis_kernel kernel(3, 2);
	kernel(
		std::make_tuple(result.data(), columns.data(), &position),
		std::make_tuple(
			contiguous_stride_tag(),
			contiguous_stride_tag(),
			broadcasting_stride_tag()
		),
		3
	);

	CHECK( result == std::vector<std::int32_t>{ 11, 21, 31 } );
}
