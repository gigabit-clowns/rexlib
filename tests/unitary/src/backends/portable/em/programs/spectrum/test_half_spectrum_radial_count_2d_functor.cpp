// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_2d_functor.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

using namespace rexlib::portable;

namespace
{

/// Count the frequencies of a full spectrum in each shell, one by one.
std::vector<double> enumerate_shells(std::int64_t extent)
{
	const auto last_shell = extent / 2;
	std::vector<double> counts(static_cast<std::size_t>(last_shell + 1));
	for (auto y = -last_shell; y < extent - last_shell; ++y)
	{
		for (auto x = -last_shell; x < extent - last_shell; ++x)
		{
			const auto radius = std::sqrt(static_cast<double>(y * y + x * x));
			const auto shell = static_cast<std::size_t>(radius + 0.5);
			if (shell < counts.size())
			{
				counts[shell] += 1.0;
			}
		}
	}

	return counts;
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_radial_count_2d_functor should count the frequencies of "
	"small spectra",
	"[half_spectrum_radial_count_2d_functor]"
)
{
	// An axis of 4 holds the frequencies 0, 1, -2 and -1. By squared
	// magnitude: one of 0; four of 1 and four of 2; two of 4 and four of 5,
	// and one of 8, whose magnitude rounds to 3.
	const half_spectrum_radial_count_2d_functor<double> even(4);
	CHECK( even(0) == 1.0 );
	CHECK( even(1) == 8.0 );
	CHECK( even(2) == 6.0 );

	// An axis of 3 holds 0, 1 and -1: four of 1 and four of 2.
	const half_spectrum_radial_count_2d_functor<double> odd(3);
	CHECK( odd(0) == 1.0 );
	CHECK( odd(1) == 8.0 );

	CHECK( half_spectrum_radial_count_2d_functor<double>(1)(0) == 1.0 );

	// An axis of 2 holds 0 and -1.
	const half_spectrum_radial_count_2d_functor<double> pair(2);
	CHECK( pair(0) == 1.0 );
	CHECK( pair(1) == 3.0 );
}

TEST_CASE(
	"half_spectrum_radial_count_2d_functor should count each frequency of the "
	"full spectrum once",
	"[half_spectrum_radial_count_2d_functor]"
)
{
	for (std::size_t extent = 1; extent < 65; ++extent)
	{
		const half_spectrum_radial_count_2d_functor<double> count(extent);
		const auto expected =
			enumerate_shells(static_cast<std::int64_t>(extent));
		for (std::size_t shell = 0; shell < expected.size(); ++shell)
		{
			INFO( "extent " << extent << ", shell " << shell );
			CHECK( count(shell) == expected[shell] );
		}
	}
}

TEST_CASE(
	"half_spectrum_radial_count_2d_functor should count in its type",
	"[half_spectrum_radial_count_2d_functor]"
)
{
	const half_spectrum_radial_count_2d_functor<float> single(8);
	const half_spectrum_radial_count_2d_functor<double> exact(8);

	CHECK( std::is_same<decltype(single(0)), float>::value );
	CHECK( std::is_same<decltype(exact(0)), double>::value );
	CHECK( static_cast<double>(single(3)) == exact(3) );
}
