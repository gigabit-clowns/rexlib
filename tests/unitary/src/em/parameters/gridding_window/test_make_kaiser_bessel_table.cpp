// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/em/parameters/gridding_window/make_kaiser_bessel_table.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstddef>
#include <cstdint>

#include <boost/math/special_functions/bessel.hpp>

using namespace rexlib;
using boost::math::cyl_bessel_i;
using Catch::Matchers::WithinRel;

TEST_CASE(
	"make_kaiser_bessel_table should sample the window in a whole number of "
	"steps of at most a 1024th of a voxel",
	"[make_kaiser_bessel_table]"
)
{
	const auto half_width = GENERATE(0.75, 1.5, 2.0, 2.3);
	const auto shape = GENERATE(0.0, 6.5, 9.0);

	const auto table = em::make_kaiser_bessel_table(half_width, shape);

	const auto count = table.get_step_count();
	CHECK(
		count == static_cast<std::int32_t>(std::ceil(half_width * 1024.0))
	);
	CHECK( table.get_half_width() == half_width );
	CHECK( table.get_scale() == static_cast<double>(count) / half_width );
	CHECK(
		table.get_tap_count() ==
			static_cast<std::int32_t>(std::ceil(2.0 * half_width))
	);

	const auto &values = table.get_values();
	REQUIRE( values.size() == static_cast<std::size_t>(count) + 3 );
	for (const std::int32_t i : { 0, count / 3, count / 2, count })
	{
		const auto ratio = static_cast<double>(i) / static_cast<double>(count);
		const auto expected = cyl_bessel_i(
			0,
			shape * std::sqrt(1.0 - ratio * ratio)
		) / cyl_bessel_i(0, shape);
		CHECK_THAT(
			values[static_cast<std::size_t>(i)],
			WithinRel(expected, 1e-14)
		);
	}
	// The window does not vanish at the half-width; two zeros follow.
	CHECK( values[static_cast<std::size_t>(count)] > 0.0 );
	CHECK( values[static_cast<std::size_t>(count) + 1] == 0.0 );
	CHECK( values[static_cast<std::size_t>(count) + 2] == 0.0 );
}
