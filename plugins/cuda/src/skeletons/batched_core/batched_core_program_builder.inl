// SPDX-License-Identifier: GPL-3.0-only

#include "batched_core_program_builder.hpp"

#include "../elementwise/elementwise_launcher_binder.hpp"
#include "../elementwise/elementwise_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/output_core_frame.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers>
inline
batched_core_plan batched_core_program_builder<Op, Launchers>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using shape_rule_type = typename Op::shape_rule_type;

	const auto &rule = shape_rule_descriptor_of<shape_rule_type>::get();
	const auto core_inputs = make_index_array(
		typename core_input_indices<shape_rule_type>::type()
	);

	const batched_core_layout_plan plan(
		make_output_core_frame(operation, output_descriptors),
		output_descriptors,
		input_descriptors,
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(core_inputs.data(), core_inputs.size()),
		batched_core_indexing::none
	);

	std::vector<std::size_t> output_element_sizes;
	for (const auto &descriptor : output_descriptors)
	{
		output_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}
	std::vector<std::size_t> input_element_sizes;
	for (const auto &descriptor : input_descriptors)
	{
		input_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}

	return batched_core_plan(
		plan,
		make_span(output_element_sizes),
		make_span(input_element_sizes)
	);
}

template <typename Op, typename Launchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
batched_core_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	batched_core_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	constexpr auto output_count = sizeof...(Outs);
	constexpr auto input_count = sizeof...(Ins);

	const auto launcher = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<Outs...>,
			type_list<Ins...>
		>::value
	];
	if (launcher == nullptr)
	{
		throw std::logic_error(
			"batched_core_program_builder: No launcher for the element types "
			"of the operands."
		);
	}

	std::array<device_core, output_count> output_cores = {};
	for (std::size_t output = 0; output < output_count; ++output)
	{
		output_cores[output] = plan.get_output_core(output);
	}
	std::array<device_core, input_count> input_cores = {};
	for (std::size_t input = 0; input < input_count; ++input)
	{
		input_cores[input] = plan.get_input_core(input);
	}

	// The cores are the same at every launch: carried by the launcher, the
	// program is the elementwise one, over the batch elements.
	bound_elementwise_launcher<output_count, input_count> bound =
		[launcher, output_cores, input_cores] (
			cudaStream_t stream,
			const launch_geometry &geometry,
			const flat_layout<output_count + input_count> &layout,
			const std::array<void*, output_count> &outputs,
			const std::array<const void*, input_count> &inputs
		)
		{
			launcher(
				stream,
				geometry,
				layout,
				outputs,
				inputs,
				output_cores,
				input_cores
			);
		};

	return std::make_shared<elementwise_program<output_count, input_count>>(
		plan.get_layout(),
		std::move(bound)
	);
}

} // namespace cuda
} // namespace rexlib
