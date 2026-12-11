// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_program_builder.hpp"

#include "reduction_program.hpp"

#include <rexlib/core/dispatch/reduction_counter.hpp>
#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>
#include <rexlib/core/operation/type_rule/type_pivot_source.hpp>

#include <cstddef>
#include <stdexcept>
#include <type_traits>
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
	using rule_type = typename Op::type_rule_type;
	static_assert(
		rule_type::pivot_count == 1,
		"The type rule of the operation must have one pivot."
	);
	using pivot = typename type_list_element<
		0,
		typename rule_type::pivot_list_type
	>::type;
	static_assert(
		pivot::source != type_pivot_source::operation,
		"An operand must supply the pivot of the type rule."
	);
	// The pivot takes the element type of the operand that supplies it.
	using pivot_type = typename type_list_element<
		pivot::index,
		typename std::conditional<
			pivot::source == type_pivot_source::input,
			type_list<Ins...>,
			type_list<Outs...>
		>::type
	>::type;

	const auto &launcher = Launchers::get()[
		static_cast<std::size_t>(numerical_type_of<pivot_type>::value)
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
