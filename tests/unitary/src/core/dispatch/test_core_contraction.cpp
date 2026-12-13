// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/core_contraction.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;
using stride_list_type = std::vector<std::ptrdiff_t>;

operand_descriptor describe(
	extent_list_type extents,
	stride_list_type strides,
	std::ptrdiff_t offset = 0
)
{
	return operand_descriptor(
		strided_layout::make_custom_layout(
			make_span(extents),
			make_span(strides),
			offset
		),
		numerical_type::complex_float64,
		nullptr
	);
}

operand_descriptor describe(extent_list_type extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::complex_float64,
		nullptr
	);
}

extent_list_type get_extents(const operand_descriptor &descriptor)
{
	extent_list_type extents;
	descriptor.get_layout().get_extents(extents);
	return extents;
}

stride_list_type get_strides(const operand_descriptor &descriptor)
{
	stride_list_type strides;
	descriptor.get_layout().get_strides(strides);
	return strides;
}

template <typename Rule>
core_contraction contract(
	const std::vector<operand_descriptor> &outputs,
	const std::vector<operand_descriptor> &inputs
)
{
	return core_contraction(
		make_span(outputs.data(), outputs.size()),
		make_span(inputs.data(), inputs.size()),
		shape_rule_descriptor_of<Rule>::get()
	);
}

} // anonymous namespace

TEST_CASE(
	"core_contraction should see the matrices of a product with the "
	"contracted axis last",
	"[core_contraction]"
)
{
	// A stack of five 2 by 3 matrices times one 3 by 4 matrix.
	const auto contraction = contract<ops::matrix_multiply_shape_rule>(
		{ describe({ 5, 2, 4 }) },
		{ describe({ 5, 2, 3 }), describe({ 3, 4 }) }
	);

	const auto inputs = contraction.get_inputs();
	REQUIRE( inputs.size() == 2 );
	CHECK( get_extents(inputs[0]) == extent_list_type{ 5, 2, 1, 3 } );
	CHECK( get_strides(inputs[0]) == stride_list_type{ 6, 3, 0, 1 } );
	CHECK( get_extents(inputs[1]) == extent_list_type{ 1, 1, 4, 3 } );
	CHECK( get_strides(inputs[1]) == stride_list_type{ 0, 0, 1, 4 } );
	CHECK(
		std::vector<std::size_t>(
			contraction.get_axes().begin(),
			contraction.get_axes().end()
		) == std::vector<std::size_t>{ 3 }
	);
}

TEST_CASE(
	"core_contraction should see a matrix by a vector and a vector by a "
	"matrix",
	"[core_contraction]"
)
{
	SECTION( "matvec" )
	{
		const auto contraction = contract<ops::matrix_vector_shape_rule>(
			{ describe({ 2 }) },
			{ describe({ 2, 3 }), describe({ 3 }) }
		);

		const auto inputs = contraction.get_inputs();
		CHECK( get_extents(inputs[0]) == extent_list_type{ 2, 3 } );
		CHECK( get_strides(inputs[0]) == stride_list_type{ 3, 1 } );
		CHECK( get_extents(inputs[1]) == extent_list_type{ 1, 3 } );
		CHECK( get_strides(inputs[1]) == stride_list_type{ 0, 1 } );
		CHECK( contraction.get_axes().size() == 1 );
		CHECK( contraction.get_axes()[0] == 1 );
	}

	SECTION( "vecmat" )
	{
		const auto contraction = contract<ops::vector_matrix_shape_rule>(
			{ describe({ 4 }) },
			{ describe({ 3 }), describe({ 3, 4 }) }
		);

		const auto inputs = contraction.get_inputs();
		CHECK( get_extents(inputs[0]) == extent_list_type{ 1, 3 } );
		CHECK( get_strides(inputs[0]) == stride_list_type{ 0, 1 } );
		CHECK( get_extents(inputs[1]) == extent_list_type{ 4, 3 } );
		CHECK( get_strides(inputs[1]) == stride_list_type{ 1, 4 } );
		CHECK( contraction.get_axes().size() == 1 );
		CHECK( contraction.get_axes()[0] == 1 );
	}
}

TEST_CASE(
	"core_contraction should keep the offsets, the strides and the "
	"broadcast batch axes of the inputs",
	"[core_contraction]"
)
{
	// Transposed matrices from offset 7, a batch axis of one that the
	// other input's batch of three broadcasts.
	const auto contraction = contract<ops::matrix_multiply_shape_rule>(
		{ describe({ 3, 2, 2 }) },
		{
			describe({ 1, 2, 2 }, { 40, 1, 2 }, 7),
			describe({ 3, 2, 2 }, { -4, 2, 1 }, 8),
		}
	);

	const auto inputs = contraction.get_inputs();
	CHECK( get_extents(inputs[0]) == extent_list_type{ 1, 2, 1, 2 } );
	CHECK( get_strides(inputs[0]) == stride_list_type{ 40, 1, 0, 2 } );
	CHECK( inputs[0].get_layout().get_offset() == 7 );
	CHECK( get_extents(inputs[1]) == extent_list_type{ 3, 1, 2, 2 } );
	CHECK( get_strides(inputs[1]) == stride_list_type{ -4, 0, 1, 2 } );
	CHECK( inputs[1].get_layout().get_offset() == 8 );
	CHECK( inputs[1].get_data_type() == numerical_type::complex_float64 );
}

TEST_CASE(
	"core_contraction should refuse operands its rule does not describe",
	"[core_contraction]"
)
{
	SECTION( "an input missing" )
	{
		CHECK_THROWS_AS(
			contract<ops::matrix_multiply_shape_rule>(
				{ describe({ 2, 4 }) },
				{ describe({ 2, 3 }) }
			),
			std::invalid_argument
		);
	}

	SECTION( "an input with more batch axes than the output" )
	{
		CHECK_THROWS_AS(
			contract<ops::matrix_vector_shape_rule>(
				{ describe({ 2 }) },
				{ describe({ 5, 2, 3 }), describe({ 3 }) }
			),
			std::invalid_argument
		);
	}

	SECTION( "an input with fewer axes than its core" )
	{
		CHECK_THROWS_AS(
			contract<ops::matrix_multiply_shape_rule>(
				{ describe({ 2, 4 }) },
				{ describe({ 3 }), describe({ 3, 4 }) }
			),
			std::invalid_argument
		);
	}
}
