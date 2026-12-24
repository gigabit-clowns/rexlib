// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scatter/scatter_kernel.hpp>

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/backends/portable/programs/reduction/amax_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>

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

// Accumulate contiguous addends into one contiguous line.
template <typename Reducer = portable::sum_reducer, typename T>
std::vector<T> scatter(
	std::vector<T> line,
	const std::vector<std::int64_t> &positions,
	const std::vector<T> &addends
)
{
	const scatter_kernel<Reducer> kernel(1, line.size());
	const T *first = addends.data();
	kernel(
		std::make_tuple(line.data(), first, positions.data()),
		std::make_tuple(
			broadcasting_stride_tag(),
			contiguous_stride_tag(),
			contiguous_stride_tag()
		),
		positions.size()
	);
	return line;
}

} // anonymous namespace

TEST_CASE(
	"scatter_kernel should accumulate every addend at its position",
	"[scatter_kernel]"
)
{
	const std::vector<double> line = { 10.0, 20.0, 30.0, 40.0 };

	CHECK(
		scatter(line, { 3, 0, 0, 2 }, { 1.0, 2.0, 4.0, 8.0 }) ==
		std::vector<double>{ 16.0, 20.0, 38.0, 41.0 }
	);
	CHECK( scatter(line, {}, {}) == line );
}

TEST_CASE(
	"scatter_kernel should count a negative position from the end and take "
	"the nearest end outside the line",
	"[scatter_kernel]"
)
{
	const std::vector<std::int32_t> line = { 0, 0, 0, 0 };
	const auto lowest = std::numeric_limits<std::int64_t>::min();
	const auto highest = std::numeric_limits<std::int64_t>::max();

	CHECK(
		scatter(line, { -1, -2, -3, -4 }, { 1, 2, 3, 4 }) ==
		std::vector<std::int32_t>{ 4, 3, 2, 1 }
	);
	CHECK(
		scatter(line, { 4, highest, -5, lowest }, { 1, 2, 4, 8 }) ==
		std::vector<std::int32_t>{ 12, 0, 0, 3 }
	);
}

TEST_CASE(
	"scatter_kernel should accumulate the addends of an element in order",
	"[scatter_kernel]"
)
{
	// One is lost beside 2^24 and kept once it is gone.
	const std::vector<float> line = { 0.0F };

	CHECK(
		scatter(line, { 0, 0, 0 }, { 16777216.0F, 1.0F, -16777216.0F }) ==
		std::vector<float>{ 0.0F }
	);
	CHECK(
		scatter(line, { 0, 0, 0 }, { 16777216.0F, -16777216.0F, 1.0F }) ==
		std::vector<float>{ 1.0F }
	);
}

TEST_CASE(
	"scatter_kernel should round to half precision after every addend",
	"[scatter_kernel]"
)
{
	// Half precision holds 2048 and 2050, and a tie goes to the even one.
	const std::vector<float16_t> line = { float16_t(2048.0F) };
	const std::vector<float16_t> addends(4, float16_t(1.0F));

	CHECK( scatter(line, { 0, 0, 0, 0 }, addends) == line );
}

TEST_CASE(
	"scatter_kernel should wrap integers and add booleans as a disjunction",
	"[scatter_kernel]"
)
{
	using limits = std::numeric_limits<std::int64_t>;

	CHECK(
		scatter<portable::sum_reducer, std::uint8_t>(
			{ 250, 1 }, { 0, 1, 0 }, { 3, 1, 4 }
		) == std::vector<std::uint8_t>{ 1, 2 }
	);
	CHECK(
		scatter<portable::sum_reducer, std::int64_t>(
			{ limits::max() }, { 0 }, { 1 }
		) == std::vector<std::int64_t>{ limits::min() }
	);

	bool flag = true;
	const bool addend = true;
	const std::int64_t position = 0;
	const scatter_kernel<portable::sum_reducer> kernel(1, 1);
	kernel(
		std::make_tuple(&flag, &addend, &position),
		std::make_tuple(
			broadcasting_stride_tag(),
			contiguous_stride_tag(),
			contiguous_stride_tag()
		),
		1
	);
	CHECK( flag );
}

TEST_CASE(
	"scatter_kernel should accumulate complex addends",
	"[scatter_kernel]"
)
{
	using complex_type = std::complex<float>;

	CHECK(
		scatter<portable::sum_reducer, complex_type>(
			{ complex_type(1.0F, 2.0F) },
			{ 0, 0 },
			{ complex_type(10.0F, 20.0F), complex_type(0.0F, 100.0F) }
		) == std::vector<complex_type>{ complex_type(11.0F, 122.0F) }
	);
}

TEST_CASE(
	"scatter_kernel should accumulate with the reducer it is given",
	"[scatter_kernel]"
)
{
	const std::vector<std::int32_t> line = { 5, 5 };

	CHECK(
		scatter<portable::amax_reducer>(line, { 0, 1, 1 }, { 3, 9, 7 }) ==
		std::vector<std::int32_t>{ 5, 9 }
	);
}

TEST_CASE(
	"scatter_kernel should step the addends and the positions by their "
	"strides, and a line by its own",
	"[scatter_kernel]"
)
{
	// The line is held backwards from its last element.
	std::vector<double> line = { 30.0, -1.0, 20.0, -1.0, 10.0 };
	const std::vector<double> addends = { 1.0, 99.0, 99.0, 2.0, 99.0, 99.0 };
	const std::vector<std::int64_t> positions = { 0, 99, 2 };

	const scatter_kernel<portable::sum_reducer> kernel(-2, 3);
	const double *first = addends.data();
	kernel(
		std::make_tuple(line.data() + 4, first, positions.data()),
		std::make_tuple(
			broadcasting_stride_tag(),
			std::ptrdiff_t(3),
			std::ptrdiff_t(2)
		),
		2
	);

	CHECK( line == std::vector<double>{ 32.0, -1.0, 20.0, -1.0, 11.0 } );
}

TEST_CASE(
	"scatter_kernel should accumulate every addend of a run into the line "
	"that starts beside it",
	"[scatter_kernel]"
)
{
	// Three lines of two values lie as the columns of two rows.
	std::vector<std::int32_t> columns = { 10, 20, 30, 11, 21, 31 };
	const std::vector<std::int32_t> addends = { 100, 200, 300 };
	const scatter_kernel<portable::sum_reducer> kernel(3, 2);
	const std::int32_t *first = addends.data();

	SECTION( "with a position each" )
	{
		const std::vector<std::int64_t> positions = { 1, 0, -1 };
		kernel(
			std::make_tuple(columns.data(), first, positions.data()),
			std::make_tuple(
				contiguous_stride_tag(),
				contiguous_stride_tag(),
				contiguous_stride_tag()
			),
			3
		);

		CHECK(
			columns ==
			std::vector<std::int32_t>{ 10, 220, 30, 111, 21, 331 }
		);
	}

	SECTION( "with one position for all of them" )
	{
		const std::int64_t position = 1;
		kernel(
			std::make_tuple(columns.data(), first, &position),
			std::make_tuple(
				contiguous_stride_tag(),
				contiguous_stride_tag(),
				broadcasting_stride_tag()
			),
			3
		);

		CHECK(
			columns ==
			std::vector<std::int32_t>{ 10, 20, 30, 111, 221, 331 }
		);
	}
}
