// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

using namespace rexlib::portable;

namespace
{

// Adds an element's double through lift and merge only.
struct doubling_reducer
{
	template <typename A, typename T>
	A lift(T value) const noexcept
	{
		return static_cast<A>(2 * value);
	}

	template <typename A>
	A merge(A accumulator, A other) const noexcept
	{
		return accumulator + other;
	}
};

// Adds an element's double when lifted and merged, and the element itself
// when accumulated, so that which one ran shows.
struct shortcut_reducer : doubling_reducer
{
	template <typename A, typename T>
	A accumulate(A accumulator, T value) const noexcept
	{
		return accumulator + static_cast<A>(value);
	}
};

} // anonymous namespace

TEST_CASE(
	"accumulate should lift and merge an element for a reducer without an "
	"accumulate of its own",
	"[accumulate]"
)
{
	STATIC_REQUIRE_FALSE(has_accumulate<doubling_reducer, int, int>::value);

	CHECK( accumulate(doubling_reducer(), 10, 3) == 16 );
}

TEST_CASE(
	"accumulate should call the accumulate of a reducer that has one",
	"[accumulate]"
)
{
	STATIC_REQUIRE(has_accumulate<shortcut_reducer, int, int>::value);

	CHECK( accumulate(shortcut_reducer(), 10, 3) == 13 );
}
