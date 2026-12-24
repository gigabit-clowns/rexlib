// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_2d_operation.hpp>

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

/// Check the output of a count against its rules.
void check_output(std::size_t extent, const operand_specification &count)
{
	const half_spectrum_radial_count_2d_operation operation(extent);
	const std::vector<operand_specification> outputs = { count };
	operation.get_signature().accept(
		operation.get_descriptor(),
		make_span(outputs),
		{}
	);
}

} // anonymous namespace

TEST_CASE(
	"half_spectrum_radial_count_2d_operation should keep the extent it was "
	"given",
	"[half_spectrum_radial_count_2d_operation]"
)
{
	const half_spectrum_radial_count_2d_operation operation(8);

	CHECK( operation.get_parameters().get_extent() == 8 );
}

TEST_CASE(
	"half_spectrum_radial_count_2d_operation should belong to the em component",
	"[half_spectrum_radial_count_2d_operation]"
)
{
	const half_spectrum_radial_count_2d_operation operation(8);

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"half_spectrum_radial_count_2d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 0)
	);
}

TEST_CASE(
	"half_spectrum_radial_count_2d_operation should reject an extent of 0",
	"[half_spectrum_radial_count_2d_operation]"
)
{
	CHECK_THROWS_AS(
		half_spectrum_radial_count_2d_operation(0),
		std::invalid_argument
	);
}

TEST_CASE(
	"half_spectrum_radial_count_2d_operation should admit an element per "
	"shell of float32 or float64",
	"[half_spectrum_radial_count_2d_operation]"
)
{
	const auto data_type =
		GENERATE(numerical_type::float32, numerical_type::float64);

	CHECK_NOTHROW( check_output(8, operand_specification({ 5 }, data_type)) );
	CHECK_NOTHROW( check_output(9, operand_specification({ 5 }, data_type)) );
	CHECK_NOTHROW( check_output(1, operand_specification({ 1 }, data_type)) );
	CHECK_NOTHROW( check_output(2, operand_specification({ 2 }, data_type)) );
}

TEST_CASE(
	"half_spectrum_radial_count_2d_operation should reject a count of the wrong "
	"shape or type",
	"[half_spectrum_radial_count_2d_operation]"
)
{
	const auto count = GENERATE(
		operand_specification({}, numerical_type::float32),
		operand_specification({ 4 }, numerical_type::float32),
		operand_specification({ 8 }, numerical_type::float32),
		operand_specification({ 5 }, numerical_type::float16),
		operand_specification({ 5 }, numerical_type::int64),
		operand_specification({ 5 }, numerical_type::complex_float32)
	);

	CHECK_THROWS_AS( check_output(8, count), std::invalid_argument );
}
