// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/backends/portable/em/parameters/gridding_window/kaiser_bessel_window.hpp> // editorconfig-checker-disable-line

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace rexlib;

namespace
{

// A window of half-width 1.5 read from 3 steps, at 0, 0.5 and 1 voxel and
// at the half-width, then the two zeros.
template <typename T>
struct small_table
{
	std::array<T, 6> values = {{ T(1), T(0.75), T(0.5), T(0.25), T(0), T(0) }};

	portable::kaiser_bessel_window<T> make_window() const noexcept
	{
		return portable::kaiser_bessel_window<T>(
			values.data(),
			3,
			T(2),
			T(1.5),
			3
		);
	}
};

} // anonymous namespace

TEMPLATE_TEST_CASE(
	"portable::kaiser_bessel_window should interpolate its table linearly",
	"[portable][kaiser_bessel_window]",
	float,
	double
)
{
	static_assert(
		std::is_trivially_copyable<
			portable::kaiser_bessel_window<TestType>
		>::value,
		"The point form is taken by value by a device."
	);
	const small_table<TestType> table;
	const auto window = table.make_window();

	CHECK( window.get_tap_count() == 3 );
	CHECK( window.get_half_width() == TestType(1.5) );
	CHECK( window.evaluate(TestType(0)) == TestType(1) );
	CHECK( window.evaluate(TestType(0.25)) == TestType(0.875) );
	CHECK( window.evaluate(TestType(-0.25)) == TestType(0.875) );
	CHECK( window.evaluate(TestType(1.25)) == TestType(0.375) );

	// Just below the half-width, the last entry; from it on, 0.
	CHECK( window.evaluate(TestType(1.49)) > TestType(0.25) );
	CHECK( window.evaluate(TestType(1.5)) == TestType(0) );
	CHECK( window.evaluate(TestType(-2)) == TestType(0) );
}

TEMPLATE_TEST_CASE(
	"portable::kaiser_bessel_window should give 0 for a distance whose step "
	"is beyond any integer, or that is not a number",
	"[portable][kaiser_bessel_window]",
	float,
	double
)
{
	const small_table<TestType> table;
	const auto window = table.make_window();
	using limits = std::numeric_limits<TestType>;
	const auto distance = GENERATE(
		TestType(1e10),
		TestType(-1e30),
		limits::max(),
		limits::infinity(),
		-limits::infinity(),
		limits::quiet_NaN()
	);

	const auto weight = window.evaluate(distance);

	CHECK( weight == TestType(0) );
	CHECK( !std::signbit(weight) );
}

TEMPLATE_TEST_CASE(
	"portable::kaiser_bessel_window should place a sample on the voxels "
	"within its half-width",
	"[portable][kaiser_bessel_window]",
	float,
	double
)
{
	const small_table<TestType> table;
	const auto window = table.make_window();
	const auto coordinate = static_cast<TestType>(
		GENERATE(0.0, 0.25, 1.5, 3.75, -0.25, -1.5, -6.125)
	);

	const auto first = window.get_first_voxel(coordinate);

	CHECK( first ==
		static_cast<std::int32_t>(std::floor(coordinate - TestType(1.5))) + 1
	);
	for (std::int32_t tap = 0; tap < window.get_tap_count(); ++tap)
	{
		const auto distance = static_cast<TestType>(first + tap) - coordinate;
		CHECK( window.get_weight(first, tap, coordinate) ==
			window.evaluate(distance) );
	}
}
