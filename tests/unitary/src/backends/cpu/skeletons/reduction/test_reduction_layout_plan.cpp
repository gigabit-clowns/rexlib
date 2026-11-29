// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/reduction_layout_plan.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor make_operand_descriptor(std::vector<std::size_t> extents)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		numerical_type::float32,
		nullptr
	);
}

// The stride of an operand along the only axis of a layout.
std::ptrdiff_t get_stride(const joint_layout &layout, std::size_t operand)
{
	REQUIRE( layout.get_extents().size() == 1 );
	return layout.get_strides(operand)[0];
}

} // anonymous namespace

TEST_CASE(
	"reduction_layout_plan should split the axes into the kept ones and the "
	"reduced ones",
	"[reduction_layout_plan]"
)
{
	// Three rows of four elements, folded along each row.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 1 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false
	);

	CHECK( plan.get_reduction_count() == 4 );

	// The kept layout holds the input and then the output.
	const auto &kept = plan.get_kept_layout();
	CHECK( kept.compute_element_count() == 3 );
	REQUIRE( kept.get_number_of_operands() == 2 );
	CHECK( get_stride(kept, 0) == 4 );
	CHECK( get_stride(kept, 1) == 1 );

	// The reduced layout holds the input alone.
	const auto &reduced = plan.get_reduced_layout();
	CHECK( reduced.compute_element_count() == 4 );
	REQUIRE( reduced.get_number_of_operands() == 1 );
	CHECK( get_stride(reduced, 0) == 1 );
}

TEST_CASE(
	"reduction_layout_plan should plan the same iteration when the reduced "
	"axes are kept with one element",
	"[reduction_layout_plan]"
)
{
	// Three rows of four elements, folded along each column.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 1, 4 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 0 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		true
	);

	CHECK( plan.get_reduction_count() == 3 );

	const auto &kept = plan.get_kept_layout();
	CHECK( kept.compute_element_count() == 4 );
	CHECK( get_stride(kept, 0) == 1 );
	CHECK( get_stride(kept, 1) == 1 );

	const auto &reduced = plan.get_reduced_layout();
	CHECK( reduced.compute_element_count() == 3 );
	CHECK( get_stride(reduced, 0) == 4 );
}

TEST_CASE(
	"reduction_layout_plan should fold every element into one output when "
	"all axes are reduced",
	"[reduction_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({})
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 2> axes = {{ 0, 1 }};

	const reduction_layout_plan plan(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false
	);

	CHECK( plan.get_reduction_count() == 12 );
	CHECK( plan.get_kept_layout().compute_element_count() == 1 );
	CHECK( plan.get_reduced_layout().compute_element_count() == 12 );
}

TEST_CASE(
	"reduction_layout_plan should add the operands of the index to the "
	"reduced layout",
	"[reduction_layout_plan]"
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3 })
	}};
	const std::array<operand_descriptor, 1> inputs = {{
		make_operand_descriptor({ 3, 4 })
	}};
	const std::array<std::size_t, 1> axes = {{ 1 }};

	const reduction_layout_plan linear(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false,
		linear_index_tag()
	);
	const reduction_layout_plan coordinates(
		make_span(outputs),
		make_span(inputs),
		make_span(axes),
		false,
		multidimensional_index_tag()
	);

	// One operand for the linear index, and one per reduced axis for the
	// coordinates. Neither changes the kept layout.
	CHECK( linear.get_reduced_layout().get_number_of_operands() == 2 );
	CHECK( coordinates.get_reduced_layout().get_number_of_operands() == 2 );
	CHECK( linear.get_kept_layout().get_number_of_operands() == 2 );
	CHECK( coordinates.get_kept_layout().get_number_of_operands() == 2 );
}
