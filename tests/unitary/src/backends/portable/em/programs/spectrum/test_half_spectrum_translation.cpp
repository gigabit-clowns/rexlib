// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_translation.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <boost/math/constants/constants.hpp>

using namespace rexlib::portable;
using boost::math::double_constants::two_pi;
using Catch::Matchers::WithinAbs;

namespace
{

/// exp(-2 pi i (k_x s_x + k_y s_y) / n) in double precision, for shifts
/// whose products by the frequencies and their sum are exact: the sum is
/// reduced modulo n exactly, then divided by n once.
std::complex<double> expected_factor(
	std::int32_t k_x,
	std::int32_t k_y,
	std::size_t n,
	double s_x,
	double s_y
)
{
	const auto extent = static_cast<double>(n);
	const auto sum = static_cast<double>(k_x) * s_x +
		static_cast<double>(k_y) * s_y;
	auto turns = -std::fmod(sum, extent) / extent;
	turns -= std::rint(turns);
	return {std::cos(two_pi * turns), std::sin(two_pi * turns)};
}

template <typename T>
void check_factors(std::size_t n, double s_x, double s_y, double tolerance)
{
	const half_spectrum_translation<std::complex<T>> translation(n, s_x, s_y);
	const auto half = static_cast<std::int32_t>(n / 2);
	for (std::int32_t k_y = -half; k_y <= half; ++k_y)
	{
		for (std::int32_t k_x = 0; k_x <= half; ++k_x)
		{
			const auto factor = translation(k_x, k_y);
			const auto expected = expected_factor(k_x, k_y, n, s_x, s_y);
			CHECK_THAT(
				static_cast<double>(factor.real()),
				WithinAbs(static_cast<double>(expected.real()), tolerance)
			);
			CHECK_THAT(
				static_cast<double>(factor.imag()),
				WithinAbs(static_cast<double>(expected.imag()), tolerance)
			);
		}
	}
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_translation should give exp(-2 pi i k.s / n) in double "
	"precision",
	"[half_spectrum_translation]"
)
{
	// The bound of the factor's analysis, 8 pi + 4 units, and the
	// reference's own roundings.
	check_factors<double>(9, 0.296875, -2.75, 4e-15);
	check_factors<double>(64, 13.125, 41.59375, 4e-15);
	check_factors<double>(255, -300.5, 1000.25, 4e-15);
}

TEST_CASE(
	"half_spectrum_translation should give exp(-2 pi i k.s / n) in single "
	"precision",
	"[half_spectrum_translation]"
)
{
	check_factors<float>(9, 0.296875, -2.75, 1e-6);
	check_factors<float>(128, 13.125, 41.59375, 1e-6);
	check_factors<float>(4096, -3000.5, 1000.25, 1e-6);
}

TEST_CASE(
	"half_spectrum_translation should keep its accuracy for large shifts",
	"[half_spectrum_translation]"
)
{
	// k s / n reaches 1e8 turns: an unreduced phase would lose about 1e-8.
	check_factors<double>(512, 4.0e8 + 0.375, -2.5e8 - 0.125, 4e-15);
	check_factors<float>(512, 4.0e8 + 0.375, -2.5e8 - 0.125, 1e-6);
}

TEST_CASE(
	"half_spectrum_translation should give 1 at the zero frequency and for "
	"no shift",
	"[half_spectrum_translation]"
)
{
	const half_spectrum_translation<std::complex<float>> shifted(
		16,
		3.7,
		-1.2
	);
	CHECK( shifted(0, 0) == std::complex<float>(1, 0) );

	const half_spectrum_translation<std::complex<double>> none;
	CHECK( none(5, -3) == std::complex<double>(1, 0) );
}

TEST_CASE(
	"half_spectrum_translation should give whole shifts the exact phase "
	"in turns",
	"[half_spectrum_translation]"
)
{
	// A shift of n / 4 moves the frequency 1 by a quarter turn.
	const half_spectrum_translation<std::complex<float>> translation(
		16,
		4,
		0
	);
	CHECK( translation.compute_turns(1, 0) == -0.25f );
	CHECK( translation.compute_turns(2, 5) == -0.5f );
	CHECK( translation.compute_turns(-8, 7) == 0.0f );
}

TEST_CASE(
	"half_spectrum_translation should split so that k r_hi is exact",
	"[half_spectrum_translation]"
)
{
	using translation = half_spectrum_translation<std::complex<float>>;
	// n / 2 = 2048 has 12 bits: 2048 * 2^(p - 1) <= 2^24.
	CHECK( translation::get_split_exponent(4096) == 13 );
	CHECK( translation::get_split_exponent(4097) == 13 );
	CHECK( translation::get_split_exponent(1) == 25 );
	CHECK(
		half_spectrum_translation<std::complex<double>>::get_split_exponent(
			64
		) == 54 - 6
	);
}

TEST_CASE(
	"half_spectrum_translation should be trivially copyable, as a kernel "
	"takes it by value",
	"[half_spectrum_translation]"
)
{
	CHECK(
		std::is_trivially_copyable<
			half_spectrum_translation<std::complex<float>>
		>::value
	);
}
