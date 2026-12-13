// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/batched_core/batched_core_loop_functor.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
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
#include <cstdint>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor make_operand_descriptor(
	std::vector<std::size_t> extents,
	numerical_type data_type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		data_type,
		nullptr
	);
}

// Writes, to the first element of the core of the output, the product of
// the first elements of the cores of its inputs.
class corner_product_kernel
{
public:
	void operator()(
		const batched_core_layout_plan&,
		const loop_schedule&,
		float *out,
		const float *left,
		const float *right
	) const noexcept
	{
		*out = *left * *right;
	}

	std::size_t get_element_cost() const noexcept
	{
		return 1;
	}

	std::size_t get_inner_count() const noexcept
	{
		return 0;
	}
};

// Writes, to the first element of the core of the output, its key plus the
// counter it is handed.
class counter_kernel
{
public:
	void operator()(
		const batched_core_layout_plan&,
		const loop_schedule&,
		float *out,
		const float*,
		const std::uint64_t *key,
		std::size_t counter
	) const noexcept
	{
		*out = static_cast<float>(*key + counter);
	}

	std::size_t get_element_cost() const noexcept
	{
		return 1;
	}

	std::size_t get_inner_count() const noexcept
	{
		return 0;
	}
};

} // anonymous namespace

TEST_CASE(
	"batched_core_loop_functor should call its kernel once per batch "
	"element with every operand placed there",
	"[batched_core_loop_functor]"
)
{
	// Three products of a 2 by 2 matrix and one 2 by 2 matrix.
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor({ 3, 2, 2 })
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor({ 3, 2, 2 }),
		make_operand_descriptor({ 2, 2 })
	}};
	batched_core_layout_plan plan(
		make_trailing_core_frame({ 3, 2, 2 }, 2),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<ops::matrix_multiply_shape_rule>::get()
			.get_input_cores(),
		core_placement::trailing,
		span<const std::size_t>(),
		batched_core_indexing::none
	);
	const batched_core_loop_functor<
		corner_product_kernel,
		no_index_tag,
		type_list<float>,
		type_list<float, float>
	> functor(corner_product_kernel(), std::move(plan));
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	std::vector<float> result(12, -1.0F);
	const std::vector<float> left = {
		2, 0, 0, 0,
		3, 0, 0, 0,
		5, 0, 0, 0
	};
	const std::vector<float> right = { 7, 0, 0, 0 };
	functor(
		std::make_tuple(result.data()),
		std::make_tuple(left.data(), right.data()),
		std::tuple<>(),
		pool
	);

	const std::vector<float> expected = {
		14, -1, -1, -1,
		21, -1, -1, -1,
		35, -1, -1, -1
	};
	CHECK( result == expected );
}

TEST_CASE(
	"batched_core_loop_functor should hand its kernel the counter of every "
	"batch element when the core is indexed",
	"[batched_core_loop_functor]"
)
{
	// Three rows of four elements, with one key for all of them.
	const std::vector<std::size_t> frame = { 3, 4 };
	const std::array<std::size_t, 1> axes = {{ 1 }};
	const std::array<std::size_t, 1> core_inputs = {{ 0 }};
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor(frame)
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor(frame),
		make_operand_descriptor({}, numerical_type::uint64)
	}};
	batched_core_layout_plan plan(
		core_frame(frame, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<ops::keyed_axiswise_shape_rule>::get()
			.get_input_cores(),
		core_placement::named,
		make_span(core_inputs),
		batched_core_indexing::linear
	);
	const batched_core_loop_functor<
		counter_kernel,
		linear_index_tag,
		type_list<float>,
		type_list<float, std::uint64_t>
	> functor(counter_kernel(), std::move(plan));

	std::vector<float> result(12, -1.0F);
	const std::vector<float> values(12, 0.0F);
	const std::uint64_t key = 100;
	functor(
		std::make_tuple(result.data()),
		std::make_tuple(values.data(), &key),
		std::tuple<>(),
		*get_serial_pool()
	);

	const std::vector<float> expected = {
		100, -1, -1, -1,
		104, -1, -1, -1,
		108, -1, -1, -1
	};
	CHECK( result == expected );
}
