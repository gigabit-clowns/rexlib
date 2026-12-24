// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_3d_operation.hpp> // editorconfig-checker-disable-line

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
const numerical_type complex_float16 = numerical_type::complex_float16;
const numerical_type complex_float32 = numerical_type::complex_float32;
const numerical_type complex_float64 = numerical_type::complex_float64;

operand_specification deduce(
	const operand_specification &left,
	const operand_specification &right
)
{
	const half_spectrum_radial_cross_power_3d_operation operation;
	const specification_list inputs = { left, right };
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
	"half_spectrum_radial_cross_power_3d_operation should belong to the em "
	"component",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const half_spectrum_radial_cross_power_3d_operation operation;

	CHECK(
		std::string(operation.get_descriptor().get_component()) ==
		"rexlib.em"
	);
	CHECK(
		std::string(operation.get_descriptor().get_name()) ==
		"half_spectrum_radial_cross_power_3d"
	);
	CHECK(
		operation.get_signature().get_arity() == operation_arity(1, 2)
	);
}

TEST_CASE(
	"half_spectrum_radial_cross_power_3d_operation should give the output an "
	"element per shell of the real type of the spectra",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const operand_specification even({ 8, 8, 5 }, complex_float32);
	const operand_specification odd({ 5, 5, 3 }, complex_float64);
	const operand_specification single({ 1, 1, 1 }, complex_float64);

	CHECK( deduce(even, even) == operand_specification({ 5 }, float32) );
	CHECK( deduce(odd, odd) == operand_specification({ 3 }, float64) );
	CHECK( deduce(single, single) == operand_specification({ 1 }, float64) );
}

TEST_CASE(
	"half_spectrum_radial_cross_power_3d_operation should broadcast the batch "
	"axes of the spectra",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const operand_specification many({ 2, 3, 8, 8, 5 }, complex_float32);
	const operand_specification one({ 8, 8, 5 }, complex_float32);
	const operand_specification column({ 2, 1, 8, 8, 5 }, complex_float32);
	const operand_specification row({ 3, 8, 8, 5 }, complex_float32);
	const operand_specification expected({ 2, 3, 5 }, float32);

	CHECK( deduce(many, many) == expected );
	CHECK( deduce(many, one) == expected );
	CHECK( deduce(one, many) == expected );
	CHECK( deduce(column, row) == expected );
	CHECK_THROWS_AS(
		deduce(
			operand_specification({ 2, 8, 8, 5 }, complex_float32),
			row
		),
		std::invalid_argument
	);
}

TEST_CASE(
	"half_spectrum_radial_cross_power_3d_operation should reject a spectrum "
	"of the wrong shape or type on either side",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const auto spectrum = GENERATE(
		operand_specification({ 5 }, complex_float32),
		operand_specification({ 8, 8, 8 }, complex_float32),
		operand_specification({ 8, 8, 6 }, complex_float32),
		operand_specification({ 8, 7, 5 }, complex_float32),
		operand_specification({ 0, 0, 1 }, complex_float32),
		operand_specification({ 8, 8, 5 }, complex_float16),
		operand_specification({ 8, 8, 5 }, float32),
		operand_specification({ 8, 8, 5 }, numerical_type::int32)
	);
	const operand_specification valid({ 8, 8, 5 }, complex_float32);

	CHECK_THROWS_AS( deduce(spectrum, spectrum), std::invalid_argument );
	CHECK_THROWS_AS( deduce(spectrum, valid), std::invalid_argument );
	CHECK_THROWS_AS( deduce(valid, spectrum), std::invalid_argument );
}

TEST_CASE(
	"half_spectrum_radial_cross_power_3d_operation should reject spectra of "
	"different extents or types",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const operand_specification spectrum({ 8, 8, 5 }, complex_float32);

	// Of the extents, 9 has as many shells as 8, and 1 would broadcast.
	const auto other = GENERATE(
		operand_specification({ 9, 9, 5 }, complex_float32),
		operand_specification({ 1, 1, 1 }, complex_float32),
		operand_specification({ 8, 8, 5 }, complex_float64)
	);

	CHECK_THROWS_AS( deduce(spectrum, other), std::invalid_argument );
	CHECK_THROWS_AS( deduce(other, spectrum), std::invalid_argument );
}

TEST_CASE(
	"half_spectrum_radial_cross_power_3d_operation should reject an output "
	"without exactly an element per shell",
	"[half_spectrum_radial_cross_power_3d_operation]"
)
{
	const half_spectrum_radial_cross_power_3d_operation operation;
	const specification_list inputs = {
		operand_specification({ 8, 8, 5 }, complex_float32),
		operand_specification({ 8, 8, 5 }, complex_float32)
	};
	const auto shell_count = GENERATE(as<std::size_t>(), 4, 6);
	const specification_list outputs = {
		operand_specification({ shell_count }, float32)
	};

	CHECK_THROWS_AS(
		operation.get_signature().accept(
			operation.get_descriptor(),
			make_span(outputs),
			make_span(inputs)
		),
		std::invalid_argument
	);
}
