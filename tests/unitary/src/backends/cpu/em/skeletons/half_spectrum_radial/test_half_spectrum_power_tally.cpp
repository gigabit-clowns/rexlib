// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp> // editorconfig-checker-disable-line

#include <complex>

using namespace rexlib::cpu;

TEST_CASE(
	"half_spectrum_power_tally should add the squared modulus of an element "
	"as many times as frequencies it stands for",
	"[half_spectrum_power_tally]"
)
{
	const half_spectrum_power_tally tally{};
	const std::complex<double> element(-3.0, 4.0);

	CHECK( tally(10.0, 1.0, element) == 35.0 );
	CHECK( tally(10.0, 2.0, element) == 60.0 );
}

TEST_CASE(
	"half_spectrum_power_tally should square a single precision element in "
	"double precision",
	"[half_spectrum_power_tally]"
)
{
	const half_spectrum_power_tally tally{};

	// 2^70 and 2^-80, whose squares float32 does not hold.
	const std::complex<float> large(0.0F, 1180591620717411303424.0F);
	const std::complex<float> small(8.271806125530277e-25F, 0.0F);

	CHECK( tally(0.0, 1.0, large) == 1.3937965749081639e42 );
	CHECK( tally(0.0, 2.0, small) == 1.3684555315672042e-48 );
}
