// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_program_builder.hpp"

#include "reduction_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/reduction_counter.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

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
reduction_plan reduction_program_builder<Op, Launchers>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	static_assert(
		Op::output_operand_count == 1,
		"A reduction has one output."
	);

	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	using indexing_type = typename Launchers::indexing_type;
	static_assert(
		indexing_type::count <= 1,
		"A reduction is handed at most the linear index of an element."
	);
	const auto &parameters = operation.get_parameters();
	const auto axes = accessors_type::get_named_axes(parameters);

	std::vector<std::vector<std::size_t>> counters;
	if (indexing_type::count != 0)
	{
		counters.push_back(make_reduction_counter(axes));
	}

	const reduction_layout_plan layouts(
		output_descriptors,
		input_descriptors,
		axes,
		accessors_type::get_keep_dimensions(parameters),
		make_span(counters)
	);

	std::vector<std::size_t> input_element_sizes;
	for (const auto &descriptor : input_descriptors)
	{
		input_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}

	return reduction_plan(
		layouts,
		make_span(input_element_sizes),
		get_size(output_descriptors[0].get_data_type()),
		indexing_type::count
	);
}

template <typename Op, typename Launchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
reduction_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	reduction_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto &launcher = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<Outs...>,
			type_list<Ins...>
		>::value
	];
	if (launcher.launch == nullptr)
	{
		throw std::logic_error(
			"reduction_program_builder: No launcher for the element types "
			"of the operands."
		);
	}

	return std::make_shared<
		reduction_program<
			sizeof...(Ins),
			Launchers::indexing_type::count
		>
	>(
		std::move(plan),
		launcher
	);
}

} // namespace cuda
} // namespace rexlib
