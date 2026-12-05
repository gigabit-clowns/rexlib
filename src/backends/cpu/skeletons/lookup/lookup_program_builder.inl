// SPDX-License-Identifier: GPL-3.0-only

#include "lookup_program_builder.hpp"

#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/elementwise/elementwise_program_builder.hpp>

#include <rexlib/core/dispatch/output_core_frame.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support
>
lookup_layout_plan
lookup_program_builder<Op, KernelFactory, Support>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using shape_rule_type = typename Op::shape_rule_type;

	const auto &rule = shape_rule_descriptor_of<shape_rule_type>::get();
	const auto walked_inputs = make_index_array(
		typename core_input_indices<shape_rule_type>::type()
	);

	return lookup_layout_plan(
		make_output_core_frame(operation, output_descriptors),
		output_descriptors,
		input_descriptors,
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(walked_inputs.data(), walked_inputs.size())
	);
}

template <
	typename Op,
	typename KernelFactory,
	template <typename...> class Support
>
template <typename... Outs, typename... Ins>
std::shared_ptr<program>
lookup_program_builder<Op, KernelFactory, Support>::make_program(
	const Op &operation,
	lookup_layout_plan &plan,
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	auto kernel = m_kernel_factory(
		operation,
		output_element_types,
		input_element_types,
		plan
	);

	using loop_functor_type = elementwise_loop_functor<
		decltype(kernel),
		no_index_tag,
		type_list<Outs...>,
		type_list<Ins...>
	>;
	return make_functor_program(
		loop_functor_type(std::move(kernel), plan.release_layout()),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
