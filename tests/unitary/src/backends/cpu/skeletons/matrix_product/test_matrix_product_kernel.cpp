// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/matrix_product/matrix_product_kernel.hpp>

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using shape_rule_type = ops::matrix_multiply_shape_rule;

using kernel_type = matrix_product_kernel<eigen_gemm::product_type<float>>;

operand_descriptor make_operand_descriptor(
	std::vector<std::size_t> extents,
	numerical_type data_type
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type,
		nullptr
	);
}

// Plan the product of operands of the given extents, with no batch axes.
batched_core_layout_plan make_plan(
	const std::vector<std::size_t> &out_extents,
	const std::vector<std::size_t> &left_extents,
	const std::vector<std::size_t> &right_extents,
	numerical_type data_type = numerical_type::float32
)
{
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor(out_extents, data_type)
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor(left_extents, data_type),
		make_operand_descriptor(right_extents, data_type)
	}};
	return batched_core_layout_plan(
		make_trailing_core_frame(out_extents, out_extents.size()),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores(),
		core_placement::trailing,
		span<const std::size_t>(),
		no_index_tag()
	);
}

loop_schedule make_schedule()
{
	return loop_schedule(*get_serial_pool(), 1);
}

operand_core row_major_core(std::size_t rows, std::size_t columns)
{
	return operand_core(
		2,
		{{ rows, columns }},
		{{ static_cast<std::ptrdiff_t>(columns), 1 }}
	);
}

} // anonymous namespace

TEST_CASE(
	"matrix_product_kernel should multiply the matrices of a batch element",
	"[matrix_product_kernel]"
)
{
	const auto plan = make_plan({ 2, 2 }, { 2, 3 }, { 3, 2 });
	const kernel_type kernel(
		row_major_core(2, 2),
		row_major_core(2, 3),
		row_major_core(3, 2),
		matrix_product_conjugation::none
	);

	const std::vector<float> left = { 1, 2, 3, 4, 5, 6 };
	const std::vector<float> right = { 1, 0, 0, 1, 1, 1 };
	std::vector<float> out(4, -1.0F);
	kernel(plan, make_schedule(), out.data(), left.data(), right.data());

	CHECK( out == std::vector<float>{ 4, 5, 10, 11 } );
}

TEST_CASE(
	"matrix_product_kernel should cost the multiplications of one product "
	"and spread none of them",
	"[matrix_product_kernel]"
)
{
	const kernel_type kernel(
		row_major_core(2, 4),
		row_major_core(2, 3),
		row_major_core(3, 4),
		matrix_product_conjugation::none
	);

	CHECK( kernel.get_element_cost() == 24 );
	CHECK( kernel.get_inner_count() == 0 );
}

TEST_CASE(
	"matrix_product_kernel should cost an empty product as one",
	"[matrix_product_kernel]"
)
{
	const kernel_type kernel(
		row_major_core(2, 4),
		row_major_core(2, 0),
		row_major_core(0, 4),
		matrix_product_conjugation::none
	);

	CHECK( kernel.get_element_cost() == 1 );
}
