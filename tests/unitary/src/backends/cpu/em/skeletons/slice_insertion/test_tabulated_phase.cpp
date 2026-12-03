// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/slice_insertion/tabulated_phase.hpp>


#include <cmath>
#include <complex>
#include <cstddef>

#include <boost/math/constants/constants.hpp>

using namespace rexlib::cpu;
using boost::math::double_constants::pi;
using Catch::Matchers::WithinAbs;

TEST_CASE(
	"tabulated_phase should factor exp(-2 pi i g . C / N), C half the extent "
	"rounded down, into x and the row",
	"[tabulated_phase]"
)
{
	const tabulated_phase<double> phase(7);

	// Stored index 5 along y is the frequency -2; stored 2 along z is 2.
	const auto result = phase.get_x_factor(3) * phase.get_row_factor(5, 2);

	const auto angle = -2.0 * pi * (3.0 - 2.0 + 2.0) * 3.0 / 7.0;
	CHECK_THAT( result.real(), WithinAbs(std::cos(angle), 1e-14) );
	CHECK_THAT( result.imag(), WithinAbs(std::sin(angle), 1e-14) );
}

TEST_CASE(
	"tabulated_phase should agree with the sign of an even extent",
	"[tabulated_phase]"
)
{
	const tabulated_phase<double> phase(8);

	const auto odd = phase.get_x_factor(1) * phase.get_row_factor(6, 0);
	const auto even = phase.get_x_factor(1) * phase.get_row_factor(6, 1);

	CHECK_THAT( odd.real(), WithinAbs(-1.0, 1e-14) );
	CHECK_THAT( odd.imag(), WithinAbs(0.0, 1e-14) );
	CHECK_THAT( even.real(), WithinAbs(1.0, 1e-14) );
	CHECK_THAT( even.imag(), WithinAbs(0.0, 1e-14) );
}

TEST_CASE(
	"tabulated_phase should give the factor along x of any frequency, "
	"which repeats every N",
	"[tabulated_phase]"
)
{
	const tabulated_phase<double> phase(7);

	for (const std::ptrdiff_t x : { -9, -1, 4, 6, 10 })
	{
		const auto angle = -2.0 * pi * static_cast<double>(x) * 3.0 / 7.0;
		const auto factor = phase.get_x_factor(x);

		INFO( "x = " << x );
		CHECK_THAT( factor.real(), WithinAbs(std::cos(angle), 1e-14) );
		CHECK_THAT( factor.imag(), WithinAbs(std::sin(angle), 1e-14) );
	}
}
