// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_correlation_tally.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <complex>
#include <limits>

using namespace rexlib::cpu;
using Catch::Matchers::WithinRel;

namespace
{

using sum_type = half_spectrum_correlation_tally::sum_type;

const double infinity = std::numeric_limits<double>::infinity();
const double nan_value = std::numeric_limits<double>::quiet_NaN();

} // anonymous namespace

TEST_CASE(
	"half_spectrum_correlation_tally should add the cross power of two "
	"elements and the power of each, as many times as frequencies they "
	"stand for",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};
	const std::complex<double> left(-3.0, 4.0);
	const std::complex<double> right(2.0, 5.0);

	const auto sums = tally({{ 1.0, 10.0, 100.0 }}, 2.0, left, right);

	CHECK( sums == sum_type{{ 29.0, 60.0, 158.0 }} );
}

TEST_CASE(
	"half_spectrum_correlation_tally should add each of the sums of two "
	"parts of a shell",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};

	const auto sums = tally.merge({{ 1.0, 2.0, 3.0 }}, {{ -4.0, 5.0, 6.0 }});

	CHECK( sums == sum_type{{ -3.0, 7.0, 9.0 }} );
}

TEST_CASE(
	"half_spectrum_correlation_tally should divide the cross power by the "
	"square root of the product of the powers",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};

	CHECK( tally.finalize({{ 3.0, 4.0, 9.0 }}, 7) == 0.5 );
	CHECK( tally.finalize({{ -3.0, 9.0, 4.0 }}, 7) == -0.5 );
}

TEST_CASE(
	"half_spectrum_correlation_tally should correlate powers whose product "
	"a double does not hold",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};

	const auto large = tally.finalize({{ 5e299, 1e300, 1e300 }}, 1);
	const auto small = tally.finalize({{ 5e-301, 1e-300, 1e-300 }}, 1);

	CHECK_THAT( large, WithinRel(0.5, 1e-15) );
	CHECK_THAT( small, WithinRel(0.5, 1e-15) );
}

TEST_CASE(
	"half_spectrum_correlation_tally should keep the correlation between -1 "
	"and 1 where the sums were rounded",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};
	const auto above = std::nextafter(1.0, 2.0);

	CHECK( tally.finalize({{ above, 1.0, 1.0 }}, 1) == 1.0 );
	CHECK( tally.finalize({{ -above, 1.0, 1.0 }}, 1) == -1.0 );
}

TEST_CASE(
	"half_spectrum_correlation_tally should give 0 where either power is 0, "
	"whatever the other sums hold",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};

	CHECK( tally.finalize({{ 0.0, 0.0, 0.0 }}, 1) == 0.0 );
	CHECK( tally.finalize({{ 0.0, 0.0, 4.0 }}, 1) == 0.0 );
	CHECK( tally.finalize({{ 0.0, 4.0, 0.0 }}, 1) == 0.0 );
	CHECK( tally.finalize({{ nan_value, 0.0, nan_value }}, 1) == 0.0 );
	CHECK( tally.finalize({{ nan_value, infinity, 0.0 }}, 1) == 0.0 );
}

TEST_CASE(
	"half_spectrum_correlation_tally should give NaN where neither power is "
	"0 and one is not finite",
	"[half_spectrum_correlation_tally]"
)
{
	const half_spectrum_correlation_tally tally{};

	CHECK( std::isnan(tally.finalize({{ nan_value, nan_value, 1.0 }}, 1)) );
	CHECK( std::isnan(tally.finalize({{ nan_value, 1.0, nan_value }}, 1)) );
	CHECK( std::isnan(tally.finalize({{ 1.0, infinity, 1.0 }}, 1)) );
	CHECK( std::isnan(tally.finalize({{ 1.0, 1.0, infinity }}, 1)) );
	CHECK( std::isnan(tally.finalize({{ infinity, infinity, 1.0 }}, 1)) );
}
