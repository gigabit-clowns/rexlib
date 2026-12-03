// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_shell_run.hpp> // editorconfig-checker-disable-line

#include <cmath>
#include <cstddef>
#include <cstdint>

using namespace rexlib::cpu;

namespace
{

std::size_t reference_shell(std::uint64_t leading, std::size_t column)
{
	const auto squared_radius =
		static_cast<double>(leading) +
		static_cast<double>(column) * static_cast<double>(column);
	return static_cast<std::size_t>(
		std::floor(std::sqrt(squared_radius) + 0.5)
	);
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_shell_run should start at the shell of its element",
	"[half_spectrum_shell_run]"
)
{
	CHECK( half_spectrum_shell_run(0, 0).get_shell() == 0 );
	CHECK( half_spectrum_shell_run(0, 7).get_shell() == 7 );
	CHECK( half_spectrum_shell_run(9, 4).get_shell() == 5 );
	CHECK( half_spectrum_shell_run(2, 0).get_shell() == 1 );
	CHECK( half_spectrum_shell_run(3, 0).get_shell() == 2 );
}

TEST_CASE(
	"half_spectrum_shell_run should follow the shell along the last axis",
	"[half_spectrum_shell_run]"
)
{
	const auto leading = GENERATE(
		as<std::uint64_t>(), 0, 1, 2, 3, 50, 4096, 1000003
	);
	const auto first = GENERATE(as<std::size_t>(), 0, 1, 17);

	half_spectrum_shell_run run(leading, first);
	for (std::size_t column = first; column < first + 2000; ++column)
	{
		REQUIRE( run.get_shell() == reference_shell(leading, column) );
		run.advance();
	}
}
