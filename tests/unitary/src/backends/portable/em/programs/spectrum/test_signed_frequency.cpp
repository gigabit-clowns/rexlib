// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/signed_frequency.hpp> // editorconfig-checker-disable-line

#include <cstdint>

using namespace rexlib::portable;

TEST_CASE(
	"signed_frequency should follow numpy.fft.fftfreq for an odd extent",
	"[signed_frequency]"
)
{
	const std::int32_t expected[] = {0, 1, 2, -2, -1};
	for (std::int32_t i = 0; i < 5; ++i)
	{
		CHECK( signed_frequency(i, std::int32_t(5)) == expected[i] );
	}
}

TEST_CASE(
	"signed_frequency should give -n / 2 at the index n / 2 of an even "
	"extent",
	"[signed_frequency]"
)
{
	const std::int64_t expected[] = {0, 1, 2, -3, -2, -1};
	for (std::int64_t i = 0; i < 6; ++i)
	{
		CHECK( signed_frequency(i, std::int64_t(6)) == expected[i] );
	}
}

TEST_CASE(
	"signed_frequency should give 0 for an extent of 1",
	"[signed_frequency]"
)
{
	CHECK( signed_frequency(std::int32_t(0), std::int32_t(1)) == 0 );
}
