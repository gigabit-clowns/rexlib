// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "operand_placement.hpp"
#include "placement_assignment.hpp"

#include <optional>
#include <vector>

using rexlib::cuda::operand_placement;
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
		{ std::nullopt, offset },
		{ strided }
	);

	REQUIRE( assignment.get_outputs().size() == 2 );
	CHECK_FALSE( assignment.get_outputs()[0].has_value() );
	CHECK(
		assignment.get_outputs()[1]->get_layout() ==
		operand_placement::layout::offset
	);
	REQUIRE( assignment.get_inputs().size() == 1 );
	CHECK(
		assignment.describe() ==
		"inputs: strided in device memory; outputs: allocated by the "
		"library, offset in host memory"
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

	const placement_assignment assignment({ contiguous }, {});

	CHECK(
		assignment.describe() ==
		"inputs: none; outputs: contiguous in device memory"
	);
}
