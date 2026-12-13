// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_program_builder.hpp"

#include "reduction_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/reduction_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers, typename Space>
inline
reduction_plan reduction_program_builder<Op, Launchers, Space>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	static_assert(
		Op::output_operand_count == 1,
		"A reduction has one output."
	);

	using indexing_type = typename Launchers::indexing_type;
	static_assert(
		indexing_type::count <= 1,
		"A reduction is handed at most the linear index of an element."
	);

	const auto layouts = Space::make_layouts(
		operation,
		output_descriptors,
		input_descriptors,
		indexing_type::count != 0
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

template <typename Op, typename Launchers, typename Space>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
reduction_program_builder<Op, Launchers, Space>::make_program(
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
