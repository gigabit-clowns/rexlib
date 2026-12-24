// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_cross_power_tally.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line

#include <complex>

using namespace rexlib::cpu;

TEST_CASE(
	"half_spectrum_cross_power_tally should add the real part of the product "
	"of the conjugate of an element and another, as many times as "
	"frequencies they stand for",
	"[half_spectrum_cross_power_tally]"
)
{
	const half_spectrum_cross_power_tally tally{};
	const std::complex<double> left(-3.0, 4.0);
	const std::complex<double> right(2.0, 5.0);

	// -6 + 20.
	CHECK( tally(10.0, 1.0, left, right) == 24.0 );
	CHECK( tally(10.0, 2.0, left, right) == 38.0 );
	CHECK( tally(10.0, 2.0, right, left) == 38.0 );
}

TEST_CASE(
	"half_spectrum_cross_power_tally should multiply single precision "
	"elements in double precision",
	"[half_spectrum_cross_power_tally]"
)
{
	const half_spectrum_cross_power_tally tally{};

	// 2^70, whose square float32 does not hold.
	const std::complex<float> large(0.0F, 1180591620717411303424.0F);

	CHECK( tally(0.0, 1.0, large, large) == 1.3937965749081639e42 );
	CHECK( tally(0.0, 1.0, large, -large) == -1.3937965749081639e42 );
}

TEST_CASE(
	"half_spectrum_cross_power_tally should add for two equal elements what "
	"half_spectrum_power_tally adds",
	"[half_spectrum_cross_power_tally]"
)
{
	const half_spectrum_cross_power_tally tally{};
	const half_spectrum_power_tally power{};
	const std::complex<double> element(0.1, -0.7);

	CHECK( tally(0.3, 2.0, element, element) == power(0.3, 2.0, element) );
}
