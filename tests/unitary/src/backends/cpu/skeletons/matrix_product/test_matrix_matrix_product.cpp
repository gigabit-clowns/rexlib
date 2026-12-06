// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/matrix_product/matrix_matrix_product.hpp>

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
#include <rexlib/ops/linalg/matmul_operation.hpp>
#include <rexlib/ops/rules/shape_rules.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using shape_rule_type = ops::matrix_multiply_shape_rule;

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

} // anonymous namespace

TEST_CASE(
	"matrix_matrix_product should make the kernel multiplying the matrix "
	"cores of a plan",
	"[matrix_matrix_product]"
)
{
	// A 2 by 3 matrix times a 3 by 2 one.
	const auto plan = make_plan({ 2, 2 }, { 2, 3 }, { 3, 2 });
	const matrix_matrix_product<eigen_gemm> factory{};

	const auto kernel = factory(
		ops::matmul_operation(),
		type_list<float>(),
		type_list<float, float>(),
		plan
	);

	CHECK( kernel.get_element_cost() == 12 );
	CHECK( kernel.get_inner_count() == 0 );

	const std::vector<float> left = { 1, 2, 3, 4, 5, 6 };
	const std::vector<float> right = { 1, 0, 0, 1, 1, 1 };
	std::vector<float> out(4, -1.0F);
	kernel(plan, make_schedule(), out.data(), left.data(), right.data());

	CHECK( out == std::vector<float>{ 4, 5, 10, 11 } );
}

TEST_CASE(
	"matrix_matrix_product should not conjugate either operand",
	"[matrix_matrix_product]"
)
{
	using complex_type = std::complex<float>;

	const auto plan = make_plan(
		{ 2, 2 }, { 2, 2 }, { 2, 2 }, numerical_type::complex_float32
	);
	const matrix_matrix_product<eigen_gemm> factory{};
	const auto kernel = factory(
		ops::matmul_operation(),
		type_list<complex_type>(),
		type_list<complex_type, complex_type>(),
		plan
	);

	const std::vector<complex_type> left = {
		{ 3, 4 }, { 1, -2 }, { 5, 1 }, { 2, -3 }
	};
	const std::vector<complex_type> identity = { 1, 0, 0, 1 };
	std::vector<complex_type> out(4);
	kernel(plan, make_schedule(), out.data(), left.data(), identity.data());

	CHECK( out == left );
}
