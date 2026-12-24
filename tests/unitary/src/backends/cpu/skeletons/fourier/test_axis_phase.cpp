// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/numerical/elementary_run_functions.hpp>
#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

#include <boost/math/constants/constants.hpp>

using namespace rexlib::cpu;
using boost::math::double_constants::pi;
using Catch::Matchers::WithinAbs;

namespace
{

sincos_run_function<double> resolve_sincos()
{
	return resolve_run_function<double>(sincos_elementary_function());
}

} // anonymous namespace

TEST_CASE(
	"fill_axis_phase should rotate each frequency by the shift",
	"[axis_phase]"
)
{
	std::vector<std::complex<double>> phases(8);
	fill_axis_phase(resolve_sincos(), phases.data(), 8, 8, 1.5);

	const double frequencies[] = { 0, 1, 2, 3, 4, -3, -2, -1 };
	for (std::size_t j = 0; j < 8; ++j)
	{
		const auto angle = 2.0 * pi * frequencies[j] * 1.5 / 8.0;
		CHECK_THAT( phases[j].real(), WithinAbs(std::cos(angle), 1e-15) );
		CHECK_THAT( phases[j].imag(), WithinAbs(std::sin(angle), 1e-15) );
	}
}

TEST_CASE(
	"fill_axis_phase should fill only the entries asked for",
	"[axis_phase]"
)
{
	std::vector<std::complex<float>> phases(5, std::complex<float>(7, 7));
	fill_axis_phase(resolve_sincos(), phases.data(), 3, 8, 0.0);

	CHECK( phases[0] == std::complex<float>(1, 0) );
	CHECK( phases[2] == std::complex<float>(1, 0) );
	CHECK( phases[3] == std::complex<float>(7, 7) );
}

TEST_CASE(
	"fill_axis_phase should give signs for a shift of half an even extent",
	"[axis_phase]"
)
{
	std::vector<std::complex<double>> phases(6);
	fill_axis_phase(resolve_sincos(), phases.data(), 6, 6, 3.0);

	for (std::size_t j = 0; j < 6; ++j)
	{
		const auto sign = j % 2 == 0 ? 1.0 : -1.0;
		CHECK_THAT( phases[j].real(), WithinAbs(sign, 1e-14) );
		CHECK_THAT( phases[j].imag(), WithinAbs(0.0, 1e-14) );
	}
}

TEST_CASE(
	"fill_axis_phase should reduce the phase of a large shift before it "
	"rounds",
	"[axis_phase]"
)
{
	// f 1000.25 / 128 is exact in double for every frequency f, so the
	// reference reduces it exactly; a phase of thousands of radians
	// rounded before its reduction would be hundreds of epsilons off.
	constexpr std::size_t extent = 128;
	constexpr double shift = 1000.25;
	std::vector<std::complex<double>> phases(extent);
	fill_axis_phase(resolve_sincos(), phases.data(), extent, extent, shift);

	const auto tolerance = 4.0 * std::numeric_limits<double>::epsilon();
	for (std::size_t j = 0; j < extent; ++j)
	{
		const auto frequency = j <= extent / 2
			? static_cast<double>(j)
			: static_cast<double>(j) - static_cast<double>(extent);
		auto turns = frequency * shift / static_cast<double>(extent);
		turns -= std::rint(turns);
		const auto angle = 2.0 * pi * turns;
		INFO( "j = " << j );
		CHECK_THAT( phases[j].real(), WithinAbs(std::cos(angle), tolerance) );
		CHECK_THAT( phases[j].imag(), WithinAbs(std::sin(angle), tolerance) );
	}
}

TEST_CASE(
	"fill_axis_phase should give a frequency the same factor however many it "
	"fills",
	"[axis_phase]"
)
{
	const std::size_t extent = 301;
	const auto shift = 7.3;
	std::vector<std::complex<double>> whole(extent);
	fill_axis_phase(resolve_sincos(), whole.data(), extent, extent, shift);

	for (const std::size_t count : { 1, 63, 64, 65, 151 })
	{
		std::vector<std::complex<double>> part(count);
		fill_axis_phase(resolve_sincos(), part.data(), count, extent, shift);
		CHECK( std::equal(part.begin(), part.end(), whole.begin()) );
	}
}
