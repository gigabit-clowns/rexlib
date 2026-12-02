// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/parameters/gridding_window/gridding_window_transform.hpp> // editorconfig-checker-disable-line

#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cmath>
#include <cstddef>

#include <boost/math/constants/constants.hpp>
#include <boost/math/special_functions/bessel.hpp>

using namespace rexlib;
using namespace rexlib::cpu;
using boost::math::double_constants::pi;
using Catch::Matchers::WithinAbs;

namespace
{

double sinc(double x)
{
	return x == 0.0 ? 1.0 : std::sin(pi * x) / (pi * x);
}

// The transform of a Kaiser-Bessel window, by the midpoint rule over its
// support.
double integrate_kaiser_bessel(
	double half_width,
	double shape,
	double frequency
)
{
	const std::size_t count = 200000;
	const auto step = 2.0 * half_width / static_cast<double>(count);

	double transform = 0.0;
	double area = 0.0;
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto distance =
			-half_width + (static_cast<double>(i) + 0.5) * step;
		const auto ratio = distance / half_width;
		const auto weight = boost::math::cyl_bessel_i(
			0, shape * std::sqrt(1.0 - ratio * ratio)
		);
		transform += weight * std::cos(2.0 * pi * frequency * distance);
		area += weight;
	}

	return transform / area;
}

} // anonymous namespace

TEST_CASE(
	"gridding_window_transform should be 1 at the frequency 0",
	"[gridding_window_transform]"
)
{
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0),
		em::gridding_window::kaiser_bessel(1.5, 0.0)
	);
	const gridding_window_transform transform(window);

	CHECK( transform.evaluate(0.0) == 1.0 );
}

TEST_CASE(
	"gridding_window_transform should be even",
	"[gridding_window_transform]"
)
{
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(2.0, 9.0)
	);
	const gridding_window_transform transform(window);

	CHECK( transform.evaluate(-0.3) == transform.evaluate(0.3) );
}

TEST_CASE(
	"gridding_window_transform of a box should be the sinc",
	"[gridding_window_transform]"
)
{
	const gridding_window_transform transform(em::gridding_window::nearest());
	const auto frequency = GENERATE(1e-9, 0.1, 0.25, 0.5, 1.0, 1.7);

	CHECK_THAT(
		transform.evaluate(frequency),
		WithinAbs(sinc(frequency), 1e-15)
	);
}

TEST_CASE(
	"gridding_window_transform of a triangle should be the squared sinc",
	"[gridding_window_transform]"
)
{
	const gridding_window_transform transform(em::gridding_window::linear());
	const auto frequency = GENERATE(1e-9, 0.1, 0.25, 0.5, 1.0, 1.7);

	CHECK_THAT(
		transform.evaluate(frequency),
		WithinAbs(sinc(frequency) * sinc(frequency), 1e-15)
	);
}

TEST_CASE(
	"gridding_window_transform of a Kaiser-Bessel window should match the "
	"integral of the window",
	"[gridding_window_transform]"
)
{
	const double half_width = 2.0;
	const double shape = 9.0;
	const gridding_window_transform transform(
		em::gridding_window::kaiser_bessel(half_width, shape)
	);

	// The root is real up to 9 / (4 pi), about 0.716, and imaginary beyond.
	const auto frequency = GENERATE(0.05, 0.25, 0.5, 0.7, 0.75, 1.3);

	CHECK_THAT(
		transform.evaluate(frequency),
		WithinAbs(integrate_kaiser_bessel(half_width, shape, frequency), 1e-8)
	);
}

TEST_CASE(
	"gridding_window_transform of a Kaiser-Bessel window with a shape of 0 "
	"should be the sinc of a box of its width",
	"[gridding_window_transform]"
)
{
	const gridding_window_transform transform(
		em::gridding_window::kaiser_bessel(1.5, 0.0)
	);
	const auto frequency = GENERATE(0.1, 0.25, 0.6);

	CHECK_THAT(
		transform.evaluate(frequency),
		WithinAbs(sinc(3.0 * frequency), 1e-15)
	);
}

TEST_CASE(
	"gridding_window_transform should be finite for the largest shape",
	"[gridding_window_transform]"
)
{
	const gridding_window_transform transform(
		em::gridding_window::kaiser_bessel(2.0, 709.0)
	);

	CHECK( transform.evaluate(0.0) == 1.0 );
	CHECK( std::isfinite(transform.evaluate(0.25)) );
	CHECK( transform.evaluate(0.25) > 0.0 );
}
