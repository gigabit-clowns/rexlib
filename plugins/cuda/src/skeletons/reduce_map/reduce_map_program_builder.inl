// SPDX-License-Identifier: GPL-3.0-only

#include "reduce_map_program_builder.hpp"

#include "reduce_map_plan.hpp"
#include "reduce_map_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers>
inline
reduce_map_layout_plan reduce_map_program_builder<Op, Launchers>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;

	return reduce_map_layout_plan(
		output_descriptors,
		input_descriptors,
		accessors_type::get_named_axes(operation.get_parameters())
	);
}

template <typename Op, typename Launchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
reduce_map_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	reduce_map_layout_plan &plan,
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
	if (launcher.reduction.launch == nullptr || launcher.map == nullptr)
	{
		throw std::logic_error(
			"reduce_map_program_builder: No launchers for the element types "
			"of the operands."
		);
	}

	const std::array<std::size_t, sizeof...(Outs)> output_element_sizes = {{
		get_size(numerical_type_of<Outs>::value)...
	}};
	const std::array<std::size_t, sizeof...(Ins)> input_element_sizes = {{
		get_size(numerical_type_of<Ins>::value)...
	}};

	return std::make_shared<
		reduce_map_program<sizeof...(Outs), sizeof...(Ins)>
	>(
		reduce_map_plan(
			plan,
			make_span(output_element_sizes),
			make_span(input_element_sizes),
			launcher.statistics_size
		),
		launcher
	);
}

} // namespace cuda
} // namespace rexlib
