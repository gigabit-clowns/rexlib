// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::em;

namespace
{

using specification_list = std::vector<operand_specification>;
using specification_pair =
	std::pair<operand_specification, operand_specification>;

const numerical_type float32 = numerical_type::float32;
const numerical_type float64 = numerical_type::float64;
const numerical_type complex_float32 = numerical_type::complex_float32;
const numerical_type complex_float64 = numerical_type::complex_float64;

operand_specification deduce(
	const operand_specification &spectrum,
	const operand_specification &shift
)
{
	const translate_half_spectrum_2d_operation operation;
	const specification_list inputs = { spectrum, shift };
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
	"translate_half_spectrum_2d_operation should belong to the em component",
	"[translate_half_spectrum_2d_operation]"
)
{
	const translate_half_spectrum_2d_operation operation;

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"translate_half_spectrum_2d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 2)
	);
}

TEST_CASE(
	"translate_half_spectrum_2d_operation should give the output the shape "
	"and the type of the spectrum",
	"[translate_half_spectrum_2d_operation]"
)
{
	CHECK(
		deduce(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 2 }, float32)
		) == operand_specification({ 8, 5 }, complex_float32)
	);
	CHECK(
		deduce(
			operand_specification({ 9, 5 }, complex_float64),
			operand_specification({ 2 }, float64)
		) == operand_specification({ 9, 5 }, complex_float64)
	);
	CHECK(
		deduce(
			operand_specification({ 1, 1 }, complex_float64),
			operand_specification({ 2 }, float64)
		) == operand_specification({ 1, 1 }, complex_float64)
	);
}

TEST_CASE(
	"translate_half_spectrum_2d_operation should broadcast the batch axes "
	"of the spectrum and the shift",
	"[translate_half_spectrum_2d_operation]"
)
{
	CHECK(
		deduce(
			operand_specification({ 3, 8, 5 }, complex_float32),
			operand_specification({ 2 }, float32)
		) == operand_specification({ 3, 8, 5 }, complex_float32)
	);
	CHECK(
		deduce(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 4, 2 }, float32)
		) == operand_specification({ 4, 8, 5 }, complex_float32)
	);
	CHECK(
		deduce(
			operand_specification({ 3, 1, 8, 5 }, complex_float64),
			operand_specification({ 4, 2 }, float64)
		) == operand_specification({ 3, 4, 8, 5 }, complex_float64)
	);
}

TEST_CASE(
	"translate_half_spectrum_2d_operation should reject operands of the "
	"wrong shape or type",
	"[translate_half_spectrum_2d_operation]"
)
{
	const auto operands = GENERATE(
		specification_pair(
			operand_specification({ 8, 4 }, complex_float32),
			operand_specification({ 2 }, float32)
		),
		specification_pair(
			operand_specification({ 5 }, complex_float32),
			operand_specification({ 2 }, float32)
		),
		specification_pair(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 3 }, float32)
		),
		specification_pair(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({}, float32)
		),
		specification_pair(
			operand_specification({ 3, 8, 5 }, complex_float32),
			operand_specification({ 4, 2 }, float32)
		),
		specification_pair(
			operand_specification({ 8, 5 }, float32),
			operand_specification({ 2 }, float32)
		),
		specification_pair(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 2 }, complex_float32)
		),
		specification_pair(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 2 }, float64)
		),
		specification_pair(
			operand_specification({ 8, 5 }, complex_float32),
			operand_specification({ 2 }, numerical_type::int32)
		),
		specification_pair(
			operand_specification(
				{ 8, 5 },
				numerical_type::complex_float16
			),
			operand_specification({ 2 }, numerical_type::float16)
		)
	);

	CHECK_THROWS_AS(
		deduce(operands.first, operands.second),
		std::invalid_argument
	);
}
