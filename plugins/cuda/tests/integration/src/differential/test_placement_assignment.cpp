// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "operand_placement.hpp"
#include "output_placement.hpp"
#include "placement_assignment.hpp"

#include <stdexcept>
#include <vector>

using rexlib::cuda::operand_placement;
using rexlib::cuda::output_placement;
using rexlib::cuda::placement_assignment;

TEST_CASE(
	"placement_assignment should hold the placement of every operand",
	"[placement_assignment][cpu]"
)
{
	const operand_placement strided(
		operand_placement::layout::strided,
		operand_placement::memory::device
	);
	const operand_placement offset(
		operand_placement::layout::offset,
		operand_placement::memory::host
	);

	const placement_assignment assignment(
		{
			output_placement::make_allocated(),
			output_placement::make_placed(offset),
			output_placement::make_on_input(0),
		},
		{ strided }
	);

	REQUIRE( assignment.get_outputs().size() == 3 );
	CHECK( assignment.get_outputs()[0].is_allocated() );
	CHECK(
		assignment.get_outputs()[1].get_placement().get_layout() ==
		operand_placement::layout::offset
	);
	CHECK( assignment.get_outputs()[2].get_input() == 0 );
	REQUIRE( assignment.get_inputs().size() == 1 );
	CHECK(
		assignment.describe() ==
		"inputs: strided in device memory; outputs: allocated by the "
		"library, offset in host memory, on input 0"
	);
}

TEST_CASE(
	"placement_assignment should reject an output on an input it cannot "
	"be",
	"[placement_assignment][cpu]"
)
{
	const operand_placement contiguous(
		operand_placement::layout::contiguous,
		operand_placement::memory::device
	);
	const operand_placement broadcast(
		operand_placement::layout::broadcast,
		operand_placement::memory::device
	);
	const auto on_first = output_placement::make_on_input(0);

	CHECK_THROWS_AS(
		placement_assignment({ on_first }, {}),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		placement_assignment({ on_first, on_first }, { contiguous }),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		placement_assignment({ on_first }, { broadcast }),
		std::invalid_argument
	);
	CHECK_NOTHROW(
		placement_assignment(
			{ on_first, output_placement::make_on_input(1) },
			{ contiguous, contiguous }
		)
	);
}

TEST_CASE(
	"placement_assignment should describe an operation without inputs",
	"[placement_assignment][cpu]"
)
{
	const operand_placement contiguous(
		operand_placement::layout::contiguous,
		operand_placement::memory::device
	);

	const placement_assignment assignment(
		{ output_placement::make_placed(contiguous) },
		{}
	);

	CHECK(
		assignment.describe() ==
		"inputs: none; outputs: contiguous in device memory"
	);
}
