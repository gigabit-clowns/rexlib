// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/preprocessing/standardize_background_operation.hpp> // editorconfig-checker-disable-line

#include "../../hardware/mock/serial_pool.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

using operation_type = em::standardize_background_operation;
using shape_rule_type = operation_type::shape_rule_type;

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

// Writes every element plus an offset.
class offset_kernel
{
public:
	explicit offset_kernel(float offset) noexcept
		: m_offset(offset)
	{
	}

	void operator()(float *result, const float *value) const noexcept
	{
		*result = *value + m_offset;
	}

private:
	float m_offset;
};

// Makes the kernel of a batch element from its key.
class offset_maker
{
public:
	template <typename Inputs>
	elementwise_element_adaptor<offset_kernel> make_map(
		const Inputs &inputs
	) const
	{
		return make_elementwise_element_adaptor(
			offset_kernel(static_cast<float>(*std::get<1>(inputs)))
		);
	}
};

struct offset_maker_factory
{
	template <typename... Outs, typename... Ins>
	offset_maker operator()(
		const operation_type&,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan&
	) const
	{
		return offset_maker();
	}
};

} // anonymous namespace

TEST_CASE(
	"core_map_kernel_factory should make a kernel mapping the core of the "
	"plan with the kernel its maker makes",
	"[core_map_kernel_factory]"
)
{
	// Two rows of three elements, with one key for all of them.
	const std::vector<std::size_t> frame = { 2, 3 };
	const std::array<std::size_t, 1> axes = {{ 1 }};
	const auto core_inputs =
		make_index_array(core_input_indices<shape_rule_type>::type());
	const std::array<operand_descriptor, 1> outputs = {{
		make_operand_descriptor(frame)
	}};
	const std::array<operand_descriptor, 2> inputs = {{
		make_operand_descriptor(frame),
		make_operand_descriptor({}, numerical_type::uint64)
	}};
	const batched_core_layout_plan plan(
		core_frame(frame, make_span(axes)),
		make_span(outputs),
		make_span(inputs),
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores(),
		shape_rule_descriptor_of<shape_rule_type>::get().get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		no_index_tag()
	);
	const core_map_kernel_factory<offset_maker_factory> factory{};

	const auto kernel = factory(
		operation_type({ 1 }, 1, -1, 1),
		type_list<float>(),
		type_list<float, std::uint64_t>(),
		plan
	);

	CHECK( kernel.get_element_cost() == 3 );
	CHECK( kernel.get_inner_count() == 3 );

	std::vector<float> result(6, -1.0F);
	const std::vector<float> values = { 1, 2, 3, 4, 5, 6 };
	const std::uint64_t key = 10;
	kernel(
		plan,
		loop_schedule(*get_serial_pool(), 1),
		result.data() + 3,
		values.data() + 3,
		&key
	);

	CHECK( result == std::vector<float>{ -1, -1, -1, 14, 15, 16 } );
}
