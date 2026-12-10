// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "operand_placement.hpp"
#include "output_placement.hpp"

using rexlib::cuda::operand_placement;
using rexlib::cuda::output_placement;

TEST_CASE(
	"output_placement should leave an output for the library to allocate",
	"[output_placement][cpu]"
)
{
	const auto placement = output_placement::make_allocated();

	CHECK( placement.is_allocated() );
	CHECK_FALSE( placement.is_on_input() );
	CHECK( placement.describe() == "allocated by the library" );
}

TEST_CASE(
	"output_placement should hold a placement of the output's own",
	"[output_placement][cpu]"
)
{
	const auto placement = output_placement::make_placed(
		operand_placement(
			operand_placement::layout::offset,
			operand_placement::memory::host
		)
	);

	CHECK_FALSE( placement.is_allocated() );
	CHECK_FALSE( placement.is_on_input() );
	CHECK(
		placement.get_placement().get_layout() ==
		operand_placement::layout::offset
	);
	CHECK(
		placement.get_placement().get_memory() ==
		operand_placement::memory::host
	);
	CHECK( placement.describe() == "offset in host memory" );
}

TEST_CASE(
	"output_placement should place an output on an input",
	"[output_placement][cpu]"
)
{
	const auto placement = output_placement::make_on_input(1);

	CHECK_FALSE( placement.is_allocated() );
	CHECK( placement.is_on_input() );
	CHECK( placement.get_input() == 1 );
	CHECK( placement.describe() == "on input 1" );
}
