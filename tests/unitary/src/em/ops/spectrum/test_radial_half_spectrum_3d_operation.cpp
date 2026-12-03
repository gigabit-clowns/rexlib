// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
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

operand_specification deduce(
	std::size_t extent,
	const operand_specification &profile
)
{
	const radial_half_spectrum_3d_operation operation(extent);
	const specification_list inputs = { profile };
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
	"radial_half_spectrum_3d_operation should keep the extent it was given",
	"[radial_half_spectrum_3d_operation]"
)
{
	const radial_half_spectrum_3d_operation operation(8);

	CHECK( operation.get_parameters().get_extent() == 8 );
}

TEST_CASE(
	"radial_half_spectrum_3d_operation should belong to the em component",
	"[radial_half_spectrum_3d_operation]"
)
{
	const radial_half_spectrum_3d_operation operation(8);

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"radial_half_spectrum_3d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 1)
	);
}

TEST_CASE(
	"radial_half_spectrum_3d_operation should reject an extent of 0",
	"[radial_half_spectrum_3d_operation]"
)
{
	CHECK_THROWS_AS(
		radial_half_spectrum_3d_operation(0),
		std::invalid_argument
	);
}

TEST_CASE(
	"radial_half_spectrum_3d_operation should give the output the half "
	"spectrum of the extent, after the batch axes of the profile",
	"[radial_half_spectrum_3d_operation]"
)
{
	CHECK(
		deduce(8, operand_specification({ 5 }, float32)) ==
		operand_specification({ 8, 8, 5 }, float32)
	);
	CHECK(
		deduce(9, operand_specification({ 5 }, float64)) ==
		operand_specification({ 9, 9, 5 }, float64)
	);
	CHECK(
		deduce(1, operand_specification({ 1 }, float64)) ==
		operand_specification({ 1, 1, 1 }, float64)
	);
	CHECK(
		deduce(8, operand_specification({ 2, 3, 5 }, float32)) ==
		operand_specification({ 2, 3, 8, 8, 5 }, float32)
	);
}

TEST_CASE(
	"radial_half_spectrum_3d_operation should reject a profile of the "
	"wrong shape or type",
	"[radial_half_spectrum_3d_operation]"
)
{
	const auto profile = GENERATE(
		operand_specification({}, float32),
		operand_specification({ 4 }, float32),
		operand_specification({ 5, 6 }, float32),
		operand_specification({ 5 }, numerical_type::float16),
		operand_specification({ 5 }, numerical_type::complex_float32),
		operand_specification({ 5 }, numerical_type::int32)
	);

	CHECK_THROWS_AS( deduce(8, profile), std::invalid_argument );
}
