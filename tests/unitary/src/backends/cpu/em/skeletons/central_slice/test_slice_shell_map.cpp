// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_shell_map.hpp>

#include "fixtures/slice_matching_cases.hpp"

#include <cstddef>
#include <cstdint>

using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"slice_shell_map should hold the extent of its slice",
	"[slice_shell_map]"
)
{
	const slice_shell_map map(12);

	CHECK( map.get_extent() == 12 );
}

TEST_CASE(
	"slice_shell_map should give every sample the norm of its frequency "
	"rounded to the nearest integer",
	"[slice_shell_map]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 2, 7, 8, 33, 64);
	const slice_shell_map map(n);

	for (std::size_t row = 0; row < n; ++row)
	{
		for (std::size_t column = 0; column < n / 2 + 1; ++column)
		{
			const auto expected = matched_shell_of(
				static_cast<std::ptrdiff_t>(column),
				matched_frequency_of(row, n)
			);
			CHECK( map.get_row(row)[column] == expected );
		}
	}
}

TEST_CASE(
	"slice_shell_map should give a row of negative frequency the shells of "
	"the row of the opposite one",
	"[slice_shell_map]"
)
{
	const slice_shell_map map(10);

	CHECK( map.get_row(4)[3] == 5 );
	CHECK( map.get_row(6)[3] == 5 );
	CHECK( map.get_row(2)[2] == 3 );
	CHECK( map.get_row(8)[2] == 3 );
}

TEST_CASE(
	"slice_shell_map should give the corners of the slice shells beyond "
	"half the extent",
	"[slice_shell_map]"
)
{
	const slice_shell_map map(8);

	CHECK( map.get_row(4)[4] == 6 );
	CHECK( map.get_row(4)[0] == 4 );
	CHECK( map.get_row(0)[4] == 4 );
}
