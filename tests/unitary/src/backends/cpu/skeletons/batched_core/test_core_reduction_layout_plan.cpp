// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/batched_core/core_reduction_layout_plan.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

const std::array<std::size_t, 1> core_images = {{ 0 }};

// The batch plan of images of 5 by 6 along the last two axes of four
// batch elements, with a key per batch element. The images start 7
// elements into their buffer.
batched_core_layout_plan make_keyed_plan()
{
	const std::vector<std::size_t> extents = { 4, 5, 6 };
	const std::vector<std::ptrdiff_t> strides = { 30, 6, 1 };
	const std::vector<std::size_t> key_extents = { 4 };
	const std::vector<std::size_t> axes = { 1, 2 };

	const std::array<operand_descriptor, 1> outputs = {{
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::float32,
			nullptr
		)
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		operand_descriptor(
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(strides),
				7
			),
			numerical_type::float32,
			nullptr
		),
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(key_extents)),
			numerical_type::uint64,
			nullptr
		)
	}};

	return batched_core_layout_plan(
		core_frame(extents, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores(),
		core_placement::named,
		make_span(core_images),
		no_index_tag()
	);
}

} // anonymous namespace

TEST_CASE(
	"core_reduction_layout_plan should write the statistics through a "
	"layout of no axes",
	"[core_reduction_layout_plan]"
)
{
	const auto plan = make_keyed_plan();

	const core_reduction_layout_plan layouts(
		plan,
		make_span(core_images),
		2,
		no_index_tag()
	);

	// The images and the two statistics.
	CHECK( layouts.get_scalar_layout().get_rank() == 0 );
	CHECK( layouts.get_scalar_layout().get_number_of_operands() == 3 );
	CHECK( layouts.get_scalar_layout().compute_element_count() == 1 );
}

TEST_CASE(
	"core_reduction_layout_plan should fold the core of the inputs carrying "
	"it, without their offset",
	"[core_reduction_layout_plan]"
)
{
	const auto plan = make_keyed_plan();

	const core_reduction_layout_plan layouts(
		plan,
		make_span(core_images),
		2,
		no_index_tag()
	);

	CHECK( layouts.get_reduced_layout().get_number_of_operands() == 1 );
	CHECK( layouts.get_reduced_layout().compute_element_count() == 30 );
	CHECK( layouts.get_reduced_layout().get_offset(0) == 0 );
}

TEST_CASE(
	"core_reduction_layout_plan should add the index operands it is asked "
	"for to the reduced layout",
	"[core_reduction_layout_plan]"
)
{
	const auto plan = make_keyed_plan();

	SECTION( "a linear index is one operand" )
	{
		const core_reduction_layout_plan layouts(
			plan,
			make_span(core_images),
			2,
			linear_index_tag()
		);

		CHECK( layouts.get_reduced_layout().get_number_of_operands() == 2 );
	}

	SECTION( "a multidimensional index is one operand per core axis" )
	{
		const core_reduction_layout_plan layouts(
			plan,
			make_span(core_images),
			2,
			multidimensional_index_tag()
		);

		CHECK( layouts.get_reduced_layout().get_number_of_operands() == 3 );
	}
}

TEST_CASE(
	"core_reduction_layout_plan should reject no input carrying the core of "
	"the outputs",
	"[core_reduction_layout_plan]"
)
{
	const auto plan = make_keyed_plan();

	CHECK_THROWS_AS(
		core_reduction_layout_plan(
			plan,
			span<const std::size_t>(),
			1,
			no_index_tag()
		),
		std::invalid_argument
	);
}
