// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/spectrum/resize_half_spectrum_3d_operation.hpp>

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

const numerical_type complex64 = numerical_type::complex_float32;
const numerical_type complex128 = numerical_type::complex_float64;

operand_specification deduce(
	std::size_t extent,
	const operand_specification &spectrum
)
{
	const resize_half_spectrum_3d_operation operation(extent);
	const specification_list inputs = { spectrum };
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
	"resize_half_spectrum_3d_operation should keep the extent it was given",
	"[resize_half_spectrum_3d_operation]"
)
{
	const resize_half_spectrum_3d_operation operation(8);

	CHECK( operation.get_parameters().get_extent() == 8 );
}

TEST_CASE(
	"resize_half_spectrum_3d_operation should belong to the em component",
	"[resize_half_spectrum_3d_operation]"
)
{
	const resize_half_spectrum_3d_operation operation(8);

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"resize_half_spectrum_3d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 1)
	);
}

TEST_CASE(
	"resize_half_spectrum_3d_operation should reject an extent of 0",
	"[resize_half_spectrum_3d_operation]"
)
{
	CHECK_THROWS_AS(
		resize_half_spectrum_3d_operation(0),
		std::invalid_argument
	);
}

TEST_CASE(
	"resize_half_spectrum_3d_operation should give the output the half "
	"spectrum of the extent, after the batch axes of the spectrum",
	"[resize_half_spectrum_3d_operation]"
)
{
	SECTION( "a smaller extent" )
	{
		CHECK(
			deduce(6, operand_specification({ 8, 8, 5 }, complex64)) ==
			operand_specification({ 6, 6, 4 }, complex64)
		);
		CHECK(
			deduce(4, operand_specification({ 7, 7, 4 }, complex128)) ==
			operand_specification({ 4, 4, 3 }, complex128)
		);
	}

	SECTION( "a larger extent" )
	{
		CHECK(
			deduce(9, operand_specification({ 6, 6, 4 }, complex64)) ==
			operand_specification({ 9, 9, 5 }, complex64)
		);
		CHECK(
			deduce(4, operand_specification({ 1, 1, 1 }, complex128)) ==
			operand_specification({ 4, 4, 3 }, complex128)
		);
	}

	SECTION( "the same extent" )
	{
		CHECK(
			deduce(8, operand_specification({ 8, 8, 5 }, complex64)) ==
			operand_specification({ 8, 8, 5 }, complex64)
		);
	}

	SECTION( "batch axes" )
	{
		CHECK(
			deduce(6, operand_specification({ 2, 3, 8, 8, 5 }, complex64)) ==
			operand_specification({ 2, 3, 6, 6, 4 }, complex64)
		);
	}

	SECTION( "a half precision spectrum" )
	{
		CHECK(
			deduce(
				6,
				operand_specification(
					{ 8, 8, 5 },
					numerical_type::complex_float16
				)
			) ==
			operand_specification({ 6, 6, 4 }, numerical_type::complex_float16)
		);
	}
}

TEST_CASE(
	"resize_half_spectrum_3d_operation should reject a spectrum of the "
	"wrong shape or type",
	"[resize_half_spectrum_3d_operation]"
)
{
	const auto spectrum = GENERATE(
		operand_specification({}, complex64),
		operand_specification({ 8, 5 }, complex64),
		operand_specification({ 8, 7, 5 }, complex64),
		operand_specification({ 8, 8, 4 }, complex64),
		operand_specification({ 8, 8, 6 }, complex64),
		operand_specification({ 0, 0, 1 }, complex64),
		operand_specification({ 8, 8, 5 }, numerical_type::float32),
		operand_specification({ 8, 8, 5 }, numerical_type::int32)
	);

	CHECK_THROWS_AS( deduce(6, spectrum), std::invalid_argument );
}
