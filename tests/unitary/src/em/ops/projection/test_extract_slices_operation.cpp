// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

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
const numerical_type float32 = numerical_type::float32;
const numerical_type float64 = numerical_type::float64;

/**
 * @brief Inputs extracting a slice of extent 4 from a volume of extent 8.
 */
specification_list make_inputs()
{
	return {
		operand_specification({ 8, 8, 5 }, complex64),
		operand_specification({ 3, 4 }, float32),
		operand_specification({ 3 }, float32)
	};
}

operand_specification deduce(
	std::size_t extent,
	const specification_list &inputs
)
{
	const extract_slices_operation operation(
		extent,
		gridding_window::linear()
	);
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
	"extract_slices_operation should keep the extent and the window it was "
	"given",
	"[extract_slices_operation]"
)
{
	const extract_slices_operation operation(
		12,
		gridding_window::kaiser_bessel(2.0, 9.0)
	);

	CHECK( operation.get_parameters().get_extent() == 12 );
	CHECK(
		operation.get_window().get_profile() ==
		gridding_profile::kaiser_bessel
	);
	CHECK( operation.get_window().get_half_width() == 2.0 );
	CHECK( operation.get_window().get_shape() == 9.0 );
}

TEST_CASE(
	"extract_slices_operation should weigh exactly unless told otherwise",
	"[extract_slices_operation]"
)
{
	const extract_slices_operation exact(8, gridding_window::linear());
	const extract_slices_operation coarse(
		8,
		gridding_window::linear(),
		weight_precision::coarse
	);

	CHECK( exact.get_weight_precision() == weight_precision::exact );
	CHECK( coarse.get_weight_precision() == weight_precision::coarse );
}

TEST_CASE(
	"extract_slices_operation should belong to the em component",
	"[extract_slices_operation]"
)
{
	const extract_slices_operation operation(8, gridding_window::nearest());

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"extract_slices"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 3)
	);
}

TEST_CASE(
	"extract_slices_operation should reject an extent of 0",
	"[extract_slices_operation]"
)
{
	CHECK_THROWS_AS(
		extract_slices_operation(0, gridding_window::linear()),
		std::invalid_argument
	);
}

TEST_CASE(
	"extract_slices_operation should give the output the half spectrum of "
	"its extent and the complex type of the volume",
	"[extract_slices_operation]"
)
{
	CHECK(
		deduce(4, make_inputs()) ==
		operand_specification({ 4, 3 }, complex64)
	);
	CHECK(
		deduce(
			5,
			{
				operand_specification({ 7, 7, 4 }, complex128),
				operand_specification({ 3, 4 }, float64),
				operand_specification({ 3 }, float64)
			}
		) == operand_specification({ 5, 3 }, complex128)
	);
	CHECK(
		deduce(
			16,
			{
				operand_specification({ 8, 8, 5 }, complex64),
				operand_specification({ 3, 4 }, float32),
				operand_specification({ 9 }, float32)
			}
		) == operand_specification({ 16, 9 }, complex64)
	);
}

TEST_CASE(
	"extract_slices_operation should broadcast the batch axes of the "
	"inputs",
	"[extract_slices_operation]"
)
{
	CHECK(
		deduce(
			4,
			{
				operand_specification({ 8, 8, 5 }, complex64),
				operand_specification({ 6, 3, 4 }, float32),
				operand_specification({ 3 }, float32)
			}
		) == operand_specification({ 6, 4, 3 }, complex64)
	);
	CHECK(
		deduce(
			4,
			{
				operand_specification({ 2, 1, 8, 8, 5 }, complex64),
				operand_specification({ 6, 3, 4 }, float32),
				operand_specification({ 2, 1, 3 }, float32)
			}
		) == operand_specification({ 2, 6, 4, 3 }, complex64)
	);
}

TEST_CASE(
	"extract_slices_operation should reject inputs of the wrong shape",
	"[extract_slices_operation]"
)
{
	auto inputs = make_inputs();

	SECTION( "a volume that is not cubic" )
	{
		inputs[0] = operand_specification({ 8, 6, 5 }, complex64);
	}
	SECTION( "a volume that is not a half spectrum" )
	{
		inputs[0] = operand_specification({ 8, 8, 8 }, complex64);
	}
	SECTION( "a volume without its three axes" )
	{
		inputs[0] = operand_specification({ 8, 5 }, complex64);
	}
	SECTION( "a transform that is not 3x4" )
	{
		inputs[1] = operand_specification({ 4, 4 }, float32);
	}
	SECTION( "radial weights of another extent" )
	{
		inputs[2] = operand_specification({ 5 }, float32);
	}
	SECTION( "batch axes that do not broadcast" )
	{
		inputs[0] = operand_specification({ 2, 8, 8, 5 }, complex64);
		inputs[1] = operand_specification({ 3, 3, 4 }, float32);
	}

	CHECK_THROWS_AS( deduce(4, inputs), std::invalid_argument );
}

TEST_CASE(
	"extract_slices_operation should reject inputs of the wrong type",
	"[extract_slices_operation]"
)
{
	auto inputs = make_inputs();

	SECTION( "a real volume" )
	{
		inputs[0] = operand_specification({ 8, 8, 5 }, float32);
	}
	SECTION( "a volume of another precision" )
	{
		inputs[0] = operand_specification({ 8, 8, 5 }, complex128);
	}
	SECTION( "a complex transform" )
	{
		inputs[1] = operand_specification({ 3, 4 }, complex64);
	}
	SECTION( "radial weights of another precision" )
	{
		inputs[2] = operand_specification({ 3 }, float64);
	}
	SECTION( "half precision" )
	{
		inputs[0] = operand_specification(
			{ 8, 8, 5 },
			numerical_type::complex_float16
		);
		inputs[1] = operand_specification({ 3, 4 }, numerical_type::float16);
		inputs[2] = operand_specification({ 3 }, numerical_type::float16);
	}

	CHECK_THROWS_AS( deduce(4, inputs), std::invalid_argument );
}
