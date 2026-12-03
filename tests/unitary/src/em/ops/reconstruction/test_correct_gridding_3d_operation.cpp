// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/reconstruction/correct_gridding_3d_operation.hpp>

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>

#include <stdexcept>
#include <string>
#include <vector>

using namespace rexlib;
using namespace rexlib::em;

namespace
{

using specification_list = std::vector<operand_specification>;

const numerical_type float32 = numerical_type::float32;
const numerical_type float64 = numerical_type::float64;

operand_specification deduce(const operand_specification &volume)
{
	const correct_gridding_3d_operation operation(
		gridding_window::linear(),
		16
	);
	const specification_list inputs = { volume };
	specification_list outputs(1);
	operation.get_signature().deduce(
		operation.get_descriptor(),
		make_span(outputs),
		make_span(inputs)
	);
	return outputs[0];
}

} // anonymous namespace

TEST_CASE(
	"correct_gridding_3d_operation should keep the window and the grid "
	"extent it was given",
	"[correct_gridding_3d_operation]"
)
{
	const correct_gridding_3d_operation operation(
		gridding_window::kaiser_bessel(2.0, 9.0),
		128
	);

	CHECK(
		operation.get_window().get_profile() ==
		gridding_profile::kaiser_bessel
	);
	CHECK( operation.get_window().get_half_width() == 2.0 );
	CHECK( operation.get_window().get_shape() == 9.0 );
	CHECK( operation.get_grid_extent() == 128 );
}

TEST_CASE(
	"correct_gridding_3d_operation should belong to the em component",
	"[correct_gridding_3d_operation]"
)
{
	const correct_gridding_3d_operation operation(
		gridding_window::nearest(),
		8
	);

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"correct_gridding_3d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 1)
	);
}

TEST_CASE(
	"correct_gridding_3d_operation should reject a grid extent of 0",
	"[correct_gridding_3d_operation]"
)
{
	CHECK_THROWS_AS(
		correct_gridding_3d_operation(gridding_window::linear(), 0),
		std::invalid_argument
	);
}

TEST_CASE(
	"correct_gridding_3d_operation should give the output the shape of the "
	"volume",
	"[correct_gridding_3d_operation]"
)
{
	CHECK(
		deduce(operand_specification({ 8, 8, 8 }, float32)) ==
		operand_specification({ 8, 8, 8 }, float32)
	);
	CHECK(
		deduce(operand_specification({ 4, 5, 6 }, float64)) ==
		operand_specification({ 4, 5, 6 }, float64)
	);
	CHECK(
		deduce(operand_specification({ 0, 5, 6 }, float64)) ==
		operand_specification({ 0, 5, 6 }, float64)
	);
	CHECK(
		deduce(operand_specification({ 2, 3, 4, 5, 6 }, float32)) ==
		operand_specification({ 2, 3, 4, 5, 6 }, float32)
	);
}

TEST_CASE(
	"correct_gridding_3d_operation should reject a volume of the wrong "
	"rank or type",
	"[correct_gridding_3d_operation]"
)
{
	const auto volume = GENERATE(
		operand_specification({ 8, 8 }, float32),
		operand_specification({ 8, 8, 8 }, numerical_type::float16),
		operand_specification({ 8, 8, 8 }, numerical_type::complex_float32),
		operand_specification({ 8, 8, 8 }, numerical_type::int32)
	);

	CHECK_THROWS_AS( deduce(volume), std::invalid_argument );
}
