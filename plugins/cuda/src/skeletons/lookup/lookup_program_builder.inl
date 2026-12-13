// SPDX-License-Identifier: GPL-3.0-only

#include "lookup_program_builder.hpp"

#include "../elementwise/elementwise_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/lookup_layout_plan.hpp>
#include <rexlib/core/dispatch/output_core_frame.hpp>
#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/meta/index_array.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/shape_rule/core_input_indices.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <array>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers>
inline
lookup_plan lookup_program_builder<Op, Launchers>::make_plan(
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
	const auto frame = make_output_core_frame(operation, output_descriptors);
	const auto counters =
		make_counters(frame.get_core_axes(), indexing_type());

	const lookup_layout_plan plan(
		frame,
		output_descriptors,
		input_descriptors,
		rule.get_input_cores(),
		rule.get_placement(),
		make_span(walked_inputs.data(), walked_inputs.size()),
		make_span(counters)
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

	return lookup_plan(
		plan,
		make_span(output_element_sizes),
		make_span(input_element_sizes)
	);
}

template <typename Op, typename Launchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program> lookup_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	lookup_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	constexpr auto output_count = sizeof...(Outs);
	constexpr auto input_count = sizeof...(Ins);
	constexpr auto index_count = indexing_type::count;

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
			"lookup_program_builder: No launcher for the element types of "
			"the operands."
		);
	}

	std::array<lookup_core, input_count> cores = {};
	for (std::size_t input = 0; input < input_count; ++input)
	{
		cores[input] = plan.get_core(input);
	}

	// The cores are the same at every launch: carried by the launcher, the
	// program is the elementwise one.
	bound_elementwise_launcher<output_count, input_count, index_count> bound =
		[launcher, cores] (
			cudaStream_t stream,
			const launch_geometry &geometry,
			const flat_layout<output_count + input_count + index_count>
				&layout,
			const std::array<void*, output_count> &outputs,
			const std::array<const void*, input_count> &inputs
		)
		{
			launcher(stream, geometry, layout, outputs, inputs, cores);
		};

	return std::make_shared<
		elementwise_program<output_count, input_count, index_count>
	>(plan.get_layout(), std::move(bound));
}

template <typename Op, typename Launchers>
inline
std::vector<std::vector<std::size_t>>
lookup_program_builder<Op, Launchers>::make_counters(
	span<const std::size_t> /*core_axes*/,
	no_index_tag
)
{
	return {};
}

template <typename Op, typename Launchers>
inline
std::vector<std::vector<std::size_t>>
lookup_program_builder<Op, Launchers>::make_counters(
	span<const std::size_t> core_axes,
	core_index_tag
)
{
	return { std::vector<std::size_t>(core_axes.begin(), core_axes.end()) };
}

} // namespace cuda
} // namespace rexlib
