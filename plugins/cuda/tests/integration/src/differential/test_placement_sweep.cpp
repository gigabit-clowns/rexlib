// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential_case.hpp"
#include "operand_placement.hpp"
#include "placement_sweep.hpp"
#include "tolerance.hpp"
#include "value_domain.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>
#include <rexlib/ops/assignment/copy_operation.hpp>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::operand_placement;
using rexlib::cuda::tolerance;
using rexlib::cuda::value_domain;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

/// An addition of a matrix and a row, which broadcasts.
differential_case make_addition()
{
	return differential_case(
		std::make_shared<ops::add_operation>(),
		{
			operand_specification({ 3, 5 }, numerical_type::float32),
			operand_specification({ 5 }, numerical_type::float32),
		},
		{ value_domain(), value_domain() },
		{ tolerance() }
	);
}

/// A copy of a scalar into a given output.
differential_case make_scalar_copy()
{
	return differential_case(
		std::make_shared<ops::copy_operation>(),
		{ operand_specification({}, numerical_type::int32) },
		{ operand_specification({}, numerical_type::int32) },
		{ value_domain() },
		{ tolerance() }
	);
}

/// A division with its remainder, whose operands are all alike.
differential_case make_division()
{
	const operand_specification operand({ 3, 5 }, numerical_type::int32);
	return differential_case(
		std::make_shared<ops::divmod_operation>(),
		{ operand, operand },
		{ value_domain(), value_domain() },
		{ tolerance(), tolerance() }
	);
}

} // anonymous namespace

TEST_CASE(
	"make_uniform_assignment should place every operand alike where the "
	"layout applies",
	"[placement_sweep][cpu]"
)
{
	const auto test = make_addition();

	const auto transposed = cuda::make_uniform_assignment(
		test,
		operand_placement(placement_layout::transposed, placement_memory::host)
	);
	const auto broadcast = cuda::make_uniform_assignment(
		test,
		operand_placement(placement_layout::broadcast, placement_memory::device)
	);

	CHECK(
		transposed.get_outputs()[0].get_placement().get_layout() ==
		placement_layout::transposed
	);
	CHECK(
		transposed.get_inputs()[0].get_layout() == placement_layout::transposed
	);
	CHECK(
		transposed.get_inputs()[1].get_layout() == placement_layout::contiguous
	);
	CHECK( transposed.get_inputs()[1].get_memory() == placement_memory::host );
	CHECK(
		broadcast.get_outputs()[0].get_placement().get_layout() ==
		placement_layout::contiguous
	);
	CHECK(
		broadcast.get_inputs()[1].get_layout() == placement_layout::broadcast
	);
}

TEST_CASE(
	"make_allocated_assignment should leave the outputs to the library",
	"[placement_sweep][cpu]"
)
{
	const auto assignment = cuda::make_allocated_assignment(make_addition());

	CHECK( assignment.get_outputs()[0].is_allocated() );
	CHECK( assignment.get_inputs().size() == 2 );
	CHECK_THROWS_AS(
		cuda::make_allocated_assignment(make_scalar_copy()),
		std::invalid_argument
	);
}

TEST_CASE(
	"make_in_place_assignments should place each output on each input of "
	"its type and extents",
	"[placement_sweep][cpu]"
)
{
	const operand_placement strided(
		placement_layout::strided,
		placement_memory::device
	);

	const auto assignments =
		cuda::make_in_place_assignments(make_division(), strided);

	// The quotient on either input or apart, and the remainder likewise,
	// but for both on one input and both apart.
	REQUIRE( assignments.size() == 6 );
	const std::vector<std::string> expected = {
		"on input 0, on input 1",
		"on input 0, strided in device memory",
		"on input 1, on input 0",
		"on input 1, strided in device memory",
		"strided in device memory, on input 0",
		"strided in device memory, on input 1",
	};
	for (std::size_t i = 0; i < assignments.size(); ++i)
	{
		CHECK(
			assignments[i].describe() ==
			"inputs: strided in device memory, strided in device memory; "
			"outputs: " + expected[i]
		);
	}
}

TEST_CASE(
	"make_in_place_assignments should keep an output off an input that "
	"differs from it or is broadcast",
	"[placement_sweep][cpu]"
)
{
	const operand_placement contiguous(
		placement_layout::contiguous,
		placement_memory::device
	);
	const operand_placement broadcast(
		placement_layout::broadcast,
		placement_memory::device
	);
	// The sum of a matrix and a row has the extents of the matrix alone.
	const auto addition = make_addition();

	const auto apart = cuda::make_in_place_assignments(addition, contiguous);
	const auto repeated = cuda::make_in_place_assignments(addition, broadcast);

	REQUIRE( apart.size() == 1 );
	CHECK( apart[0].get_outputs()[0].get_input() == 0 );
	CHECK( repeated.empty() );
}

TEST_CASE(
	"make_layout_sweep should place each operand in each layout, then all "
	"of them",
	"[placement_sweep][cpu]"
)
{
	const auto test = make_addition();
	const std::vector<placement_memory> device = { placement_memory::device };
	const std::vector<placement_memory> both = {
		placement_memory::device,
		placement_memory::host,
	};

	const auto sweep = cuda::make_layout_sweep(test, make_span(device));
	const auto wider = cuda::make_layout_sweep(test, make_span(both));

	// Allocated and contiguous; 5 layouts of the result, 6 of the matrix
	// and 4 of the row one at a time; 6 layouts on two operands or more.
	CHECK( sweep.size() == 2 + 15 + 6 );
	// Host memory adds as many, with the contiguous layout among them.
	CHECK( wider.size() == sweep.size() + 3 + 15 + 1 + 6 );
	CHECK( sweep[0].get_outputs()[0].is_allocated() );
	for (const auto &assignment : wider)
	{
		const auto outputs = assignment.get_outputs();
		const auto &output = outputs[0];
		CHECK(
			(
				output.is_allocated() ||
				output.get_placement().get_layout() !=
				placement_layout::broadcast
			)
		);
	}
}

TEST_CASE(
	"make_layout_sweep should place a scalar only at an offset",
	"[placement_sweep][cpu]"
)
{
	const std::vector<placement_memory> device = { placement_memory::device };

	const auto sweep =
		cuda::make_layout_sweep(make_scalar_copy(), make_span(device));

	// Contiguous; each operand at an offset; both of them at an offset.
	REQUIRE( sweep.size() == 4 );
	CHECK(
		sweep[3].get_outputs()[0].get_placement().get_layout() ==
		placement_layout::offset
	);
	CHECK( sweep[3].get_inputs()[0].get_layout() == placement_layout::offset );
}
