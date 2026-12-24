// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_3d_functor.hpp> // editorconfig-checker-disable-line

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
	const auto end = extent - last_shell;
	std::vector<double> counts(static_cast<std::size_t>(last_shell + 1));
	for (auto z = -last_shell; z < end; ++z)
	{
		for (auto y = -last_shell; y < end; ++y)
		{
			for (auto x = -last_shell; x < end; ++x)
			{
				const auto radius = std::sqrt(
					static_cast<double>(z * z + y * y + x * x)
				);
				const auto shell = static_cast<std::size_t>(radius + 0.5);
				if (shell < counts.size())
				{
					counts[shell] += 1.0;
				}
			}
		}
	}

	return counts;
}

/// Count the frequencies of the last shell of an even extent row by row:
/// those along x are the integers between two square roots, and none is
/// extent / 2.
std::uint64_t count_last_shell(std::int64_t extent)
{
	const auto shell = extent / 2;
	const auto inner = shell * (shell - 1);
	const auto outer = shell * (shell + 1);
	std::uint64_t count = 0;
	for (std::int64_t z = 0; z <= shell; ++z)
	{
		for (std::int64_t y = 0; y <= shell; ++y)
		{
			const auto lead = z * z + y * y;
			if (lead > outer)
			{
				break;
			}

			// The integers of a magnitude whose square is at most a bound,
			// within an axis from -shell to shell - 1.
			const auto count_up_to = [shell] (std::int64_t bound)
			{
				if (bound < 0)
				{
					return std::int64_t(0);
				}
				const auto root = static_cast<std::int64_t>(
					std::sqrt(static_cast<double>(bound))
				);
				return root < shell ? 2 * root + 1 : 2 * shell;
			};
			const auto columns =
				count_up_to(outer - lead) - count_up_to(inner - lead);
			const std::int64_t planes = z == 0 || z == shell ? 1 : 2;
			const std::int64_t rows = y == 0 || y == shell ? 1 : 2;
			count += static_cast<std::uint64_t>(planes * rows * columns);
		}
	}

	return count;
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_radial_count_3d_functor should count the frequencies of "
	"small spectra",
	"[half_spectrum_radial_count_3d_functor]"
)
{
	// An axis of 3 holds the frequencies 0, 1 and -1. By squared magnitude:
	// one of 0, six of 1, twelve of 2, and eight of 3, whose magnitude
	// rounds to 2.
	const half_spectrum_radial_count_3d_functor<double> odd(3);
	CHECK( odd(0) == 1.0 );
	CHECK( odd(1) == 18.0 );

	CHECK( half_spectrum_radial_count_3d_functor<double>(1)(0) == 1.0 );

	// An axis of 2 holds 0 and -1: three of 1, three of 2 and one of 3.
	const half_spectrum_radial_count_3d_functor<double> pair(2);
	CHECK( pair(0) == 1.0 );
	CHECK( pair(1) == 6.0 );
}

TEST_CASE(
	"half_spectrum_radial_count_3d_functor should count each frequency of the "
	"full spectrum once",
	"[half_spectrum_radial_count_3d_functor]"
)
{
	for (std::size_t extent = 1; extent < 33; ++extent)
	{
		const half_spectrum_radial_count_3d_functor<double> count(extent);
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
	"half_spectrum_radial_count_3d_functor should count in its type",
	"[half_spectrum_radial_count_3d_functor]"
)
{
	const half_spectrum_radial_count_3d_functor<float> single(8);
	const half_spectrum_radial_count_3d_functor<double> exact(8);

	CHECK( std::is_same<decltype(single(0)), float>::value );
	CHECK( std::is_same<decltype(exact(0)), double>::value );
	CHECK( static_cast<double>(single(3)) == exact(3) );
}

TEST_CASE(
	"half_spectrum_radial_count_3d_functor should round a count its type "
	"does not represent to the nearest value",
	"[half_spectrum_radial_count_3d_functor]"
)
{
	const std::size_t extent = 2400;
	const auto expected = count_last_shell(2400);
	const auto rounded = static_cast<float>(expected);
	REQUIRE( expected > (std::uint64_t(1) << 24) );
	REQUIRE( static_cast<std::uint64_t>(rounded) != expected );

	const half_spectrum_radial_count_3d_functor<double> exact(extent);
	const half_spectrum_radial_count_3d_functor<float> single(extent);
	CHECK( exact(extent / 2) == static_cast<double>(expected) );
	CHECK( single(extent / 2) == rounded );
}
