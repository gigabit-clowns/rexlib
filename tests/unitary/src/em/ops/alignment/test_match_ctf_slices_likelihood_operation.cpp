// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>

#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::em;

namespace
{

using specification_list = std::vector<operand_specification>;

const numerical_type complex64 = numerical_type::complex_float32;
const numerical_type float32 = numerical_type::float32;

REXLIB_CONST_CONSTEXPR double infinity =
	std::numeric_limits<double>::infinity();
REXLIB_CONST_CONSTEXPR double not_a_number =
	std::numeric_limits<double>::quiet_NaN();

ctf_optics make_optics()
{
	return ctf_optics(300, 2.7, 0.1);
}

/**
 * @brief Inputs scoring 5 images of extent 4 against 3 transforms and 2
 * shifts of a volume of extent 8.
 */
specification_list make_inputs()
{
	return {
		operand_specification({ 5, 3, 2 }, float32),
		operand_specification({ 5, 1, 1, 4, 3 }, complex64),
		operand_specification({ 8, 8, 5 }, complex64),
		operand_specification({ 3, 1, 3, 4 }, float32),
		operand_specification({ 2, 2 }, float32),
		operand_specification({ 5, 1, 1, 4 }, float32),
		operand_specification({ 3 }, float32)
	};
}

specification_list deduce(const specification_list &inputs)
{
	const match_ctf_slices_likelihood_operation operation(
		gridding_window::linear(),
		make_optics(),
		1.5
	);
	specification_list outputs(1);
	operation.get_signature().deduce(
		operation.get_descriptor(),
		make_span(outputs),
		make_span(inputs)
	);
	return outputs;
}

} // anonymous namespace

TEST_CASE(
	"match_ctf_slices_likelihood_operation should keep the window, the optics "
	"and the pixel size it was given",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const match_ctf_slices_likelihood_operation operation(
		gridding_window::nearest(),
		ctf_optics(200, 2.0, 0.07),
		1.25
	);

	CHECK( operation.get_window().get_profile() == gridding_profile::box );
	CHECK( operation.get_optics().get_voltage() == 200 );
	CHECK( operation.get_optics().get_spherical_aberration() == 2.0 );
	CHECK( operation.get_optics().get_amplitude_contrast() == 0.07 );
	CHECK( operation.get_pixel_size() == 1.25 );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should weigh exactly unless told "
	"otherwise",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const match_ctf_slices_likelihood_operation exact(
		gridding_window::linear(),
		make_optics(),
		1.5
	);
	const match_ctf_slices_likelihood_operation coarse(
		gridding_window::linear(),
		make_optics(),
		1.5,
		weight_precision::coarse
	);

	CHECK( exact.get_weight_precision() == weight_precision::exact );
	CHECK( coarse.get_weight_precision() == weight_precision::coarse );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should belong to the em component",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const match_ctf_slices_likelihood_operation operation(
		gridding_window::linear(),
		make_optics(),
		1.0
	);

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"match_ctf_slices_likelihood"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 7)
	);
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should reject a pixel size that is "
	"not finite and positive",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const auto pixel_size = GENERATE(0.0, -1.0, infinity, not_a_number);

	CHECK_THROWS_AS(
		match_ctf_slices_likelihood_operation(
			gridding_window::linear(),
			make_optics(),
			pixel_size
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should give the output the shape "
	"and type of the prior",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const auto outputs = deduce(make_inputs());

	CHECK( outputs[0] == operand_specification({ 5, 3, 2 }, float32) );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should reduce the axes the prior "
	"lacks or holds with an extent of one",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const auto prior = GENERATE(
		operand_specification({ 5, 1, 2 }, float32),
		operand_specification({ 3, 2 }, float32),
		operand_specification({ 1, 1, 1 }, float32),
		operand_specification({}, float32)
	);

	auto inputs = make_inputs();
	inputs[0] = prior;

	CHECK( deduce(inputs)[0] == prior );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should score in double precision",
	"[match_ctf_slices_likelihood_operation]"
)
{
	const auto float64 = numerical_type::float64;
	const auto complex128 = numerical_type::complex_float64;
	const specification_list inputs = {
		operand_specification({ 2 }, float64),
		operand_specification({ 5, 3 }, complex128),
		operand_specification({ 9, 9, 5 }, complex128),
		operand_specification({ 3, 4 }, float64),
		operand_specification({ 2, 2 }, float64),
		operand_specification({ 4 }, float64),
		operand_specification({ 3 }, float64)
	};

	CHECK( deduce(inputs)[0] == operand_specification({ 2 }, float64) );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should reject a prior that does not "
	"broadcast against the other inputs",
	"[match_ctf_slices_likelihood_operation]"
)
{
	auto inputs = make_inputs();
	inputs[0] = operand_specification({ 4, 3, 2 }, float32);

	CHECK_THROWS_AS( deduce(inputs), std::invalid_argument );
}

TEST_CASE(
	"match_ctf_slices_likelihood_operation should reject an operand of the "
	"wrong shape or type",
	"[match_ctf_slices_likelihood_operation]"
)
{
	std::size_t input = 0;
	operand_specification operand;
	std::tie(input, operand) = GENERATE(
		table<std::size_t, operand_specification>({
			{ 0, operand_specification({ 5, 3, 2 }, complex64) },
			{ 0, operand_specification({ 5, 3, 2 }, numerical_type::int32) },
			{ 1, operand_specification({ 5, 1, 1, 4, 4 }, complex64) },
			{ 1, operand_specification({ 5, 1, 1, 4, 3 }, float32) },
			{ 2, operand_specification({ 8, 8, 8 }, complex64) },
			{ 2, operand_specification({ 8, 7, 5 }, complex64) },
			{ 3, operand_specification({ 3, 1, 4, 4 }, float32) },
			{ 4, operand_specification({ 2, 3 }, float32) },
			{ 4, operand_specification({ 2, 2 }, numerical_type::float64) },
			{ 5, operand_specification({ 5, 1, 1, 3 }, float32) },
			{ 6, operand_specification({ 4 }, float32) },
			{ 6, operand_specification({ 3 }, complex64) }
		})
	);

	auto inputs = make_inputs();
	inputs[input] = operand;

	CHECK_THROWS_AS( deduce(inputs), std::invalid_argument );
}
