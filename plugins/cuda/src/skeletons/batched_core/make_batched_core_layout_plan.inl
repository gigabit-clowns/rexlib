// SPDX-License-Identifier: GPL-3.0-only

#include "make_batched_core_layout_plan.hpp"

#include <rexlib/core/dispatch/output_core_frame.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

namespace rexlib
{
namespace cuda
{

template <typename Op>
inline
batched_core_layout_plan make_batched_core_layout_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	using shape_rule_type = typename Op::shape_rule_type;
	const auto &rule = shape_rule_descriptor_of<shape_rule_type>::get();
	const auto core_inputs = make_index_array(
		typename core_input_indices<shape_rule_type>::type()
	);
	return batched_core_layout_plan(
		make_output_core_frame(operation, output_descriptors),
		output_descriptors,
		input_descriptors,
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		batched_core_indexing::none
	);
}

} // namespace cuda
} // namespace rexlib
