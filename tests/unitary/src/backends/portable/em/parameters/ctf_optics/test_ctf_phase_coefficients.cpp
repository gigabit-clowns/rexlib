// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/parameters/ctf_optics/ctf_phase_coefficients.hpp> // editorconfig-checker-disable-line

#include <type_traits>

using namespace rexlib::portable;

TEST_CASE(
	"ctf_phase_coefficients should hold the coefficients it is given",
	"[ctf_phase_coefficients]"
)
{
	const ctf_phase_coefficients coefficients(3.5e-3, 2.25e-8, 0.07);

	CHECK( coefficients.get_defocus_scale() == 3.5e-3 );
	CHECK( coefficients.get_aberration() == 2.25e-8 );
	CHECK( coefficients.get_amplitude_phase() == 0.07 );
}

TEST_CASE(
	"ctf_phase_coefficients should be trivially copyable, as a kernel takes "
	"it by value",
	"[ctf_phase_coefficients]"
)
{
	CHECK( std::is_trivially_copyable<ctf_phase_coefficients>::value );
}
