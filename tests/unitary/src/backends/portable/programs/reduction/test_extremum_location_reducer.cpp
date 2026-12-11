// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/argmax_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/argmin_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/extremum_location_reducer.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib::portable;

namespace
{

using smallest_reducer = extremum_location_reducer<extremum::smallest>;
using largest_reducer = extremum_location_reducer<extremum::largest>;

const float not_a_number = std::numeric_limits<float>::quiet_NaN();

// Fold a run in index order, from the lift of its first element.
template <typename Reducer, typename T, std::size_t N>
std::int64_t locate(const Reducer &reducer, const std::array<T, N> &values)
{
	using accumulator_type = extremum_location<T>;

	auto accumulator = reducer.template lift<accumulator_type>(values[0], 0);
	for (std::size_t i = 1; i < N; ++i)
	{
		accumulator = reducer.merge(
			accumulator,
			reducer.template lift<accumulator_type>(
				values[i],
				static_cast<std::int64_t>(i)
			)
		);
	}
	return reducer.finalize(accumulator, N);
}

template <typename T>
extremum_location<T> make_location(T value, std::int64_t index)
{
	return extremum_location<T>{ value, index };
}

} // anonymous namespace

TEST_CASE(
	"extremum_location_reducer should accumulate the input's computed type "
	"beside an index",
	"[extremum_location_reducer]"
)
{
	// The output holds an index, so the value is typed on the input.
	STATIC_REQUIRE(
		std::is_same<
			smallest_reducer::accumulator_type<std::int64_t, float>,
			extremum_location<float>
		>::value
	);
	STATIC_REQUIRE(
		std::is_same<
			largest_reducer::accumulator_type<std::int64_t, double>,
			extremum_location<double>
		>::value
	);
}

TEST_CASE(
	"extremum_location_reducer should lift an element with its index",
	"[extremum_location_reducer]"
)
{
	const smallest_reducer reducer;

	const auto accumulator =
		reducer.lift<extremum_location<double>>(2.5F, 7);

	CHECK( accumulator.value == 2.5 );
	CHECK( accumulator.index == 7 );
}

TEST_CASE(
	"extremum_location_reducer should locate the extremum of a run",
	"[extremum_location_reducer]"
)
{
	const std::array<float, 4> values = { 1.0F, 9.0F, 3.0F, 2.0F };

	CHECK( locate(largest_reducer(), values) == 1 );
	CHECK( locate(smallest_reducer(), values) == 0 );
	CHECK( locate(argmax_reducer(), values) == 1 );
	CHECK( locate(argmin_reducer(), values) == 0 );
}

TEST_CASE(
	"extremum_location_reducer should resolve a tie to the smallest index",
	"[extremum_location_reducer]"
)
{
	const std::array<int, 4> values = { 4, 7, 7, 4 };

	CHECK( locate(largest_reducer(), values) == 1 );
	CHECK( locate(smallest_reducer(), values) == 0 );
}

TEST_CASE(
	"extremum_location_reducer should merge a tie into the smallest index "
	"whichever side holds it",
	"[extremum_location_reducer]"
)
{
	// A backend visits the elements in any order, so the smaller index may
	// well arrive last.
	const largest_reducer reducer;
	const auto early = make_location(7.0F, 1);
	const auto late = make_location(7.0F, 3);

	CHECK( reducer.merge(early, late).index == 1 );
	CHECK( reducer.merge(late, early).index == 1 );
}

TEST_CASE(
	"extremum_location_reducer should merge into the extremum whichever "
	"side holds it",
	"[extremum_location_reducer]"
)
{
	const largest_reducer largest;
	const smallest_reducer smallest;
	const auto small = make_location(3.0F, 7);
	const auto large = make_location(9.0F, 2);

	CHECK( largest.merge(small, large).index == 2 );
	CHECK( largest.merge(large, small).index == 2 );
	CHECK( smallest.merge(small, large).index == 7 );
	CHECK( smallest.merge(large, small).index == 7 );
}

TEST_CASE(
	"extremum_location_reducer should locate a NaN as either extremum",
	"[extremum_location_reducer]"
)
{
	const std::array<float, 4> values = {
		1.0F, not_a_number, 3.0F, 2.0F
	};

	CHECK( locate(largest_reducer(), values) == 1 );
	CHECK( locate(smallest_reducer(), values) == 1 );
}

TEST_CASE(
	"extremum_location_reducer should resolve a tie between NaNs to the "
	"smallest index",
	"[extremum_location_reducer]"
)
{
	// Neither displaces the other, so they tie as two equal elements do.
	const smallest_reducer reducer;
	const auto early = make_location(not_a_number, 2);
	const auto late = make_location(not_a_number, 4);

	CHECK( reducer.merge(late, early).index == 2 );
	CHECK( reducer.merge(early, late).index == 2 );
}

TEST_CASE(
	"extremum_location_reducer should tie zeros of opposite signs",
	"[extremum_location_reducer]"
)
{
	const std::array<double, 2> negative_first = { -0.0, 0.0 };
	const std::array<double, 2> positive_first = { 0.0, -0.0 };

	CHECK( locate(smallest_reducer(), negative_first) == 0 );
	CHECK( locate(smallest_reducer(), positive_first) == 0 );
	CHECK( locate(largest_reducer(), negative_first) == 0 );
	CHECK( locate(largest_reducer(), positive_first) == 0 );
}

TEST_CASE(
	"extremum_location_reducer should order booleans",
	"[extremum_location_reducer]"
)
{
	const std::array<bool, 4> values = { false, false, true, false };

	CHECK( locate(largest_reducer(), values) == 2 );
	CHECK( locate(smallest_reducer(), values) == 0 );
}

TEST_CASE(
	"extremum_location_reducer should give the index of the accumulator",
	"[extremum_location_reducer]"
)
{
	const largest_reducer reducer;

	CHECK( reducer.finalize(make_location(9.0F, 4), 6) == 4 );
}
