// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_program_builder.hpp"

#include "top_selection_program.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers>
inline
top_selection_plan top_selection_program_builder<Op, Launchers>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	static_assert(
		Op::output_operand_count == 2 && Op::input_operand_count == 1,
		"A selection has two outputs and one input."
	);

	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto axes =
		accessors_type::get_named_axes(operation.get_parameters());

	const scan_layout_plan layouts(
		output_descriptors,
		input_descriptors,
		axes[0],
		std::numeric_limits<std::size_t>::max()
	);

	return top_selection_plan(
		layouts,
		get_size(input_descriptors[0].get_data_type())
	);
}

template <typename Op, typename Launchers>
template <typename T>
inline
std::shared_ptr<program>
top_selection_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	top_selection_plan &plan,
	type_list<T, std::int64_t> /*output_element_types*/,
	type_list<T> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto &launcher = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<T, std::int64_t>,
			type_list<T>
		>::value
	];
	if (
		launcher.select == nullptr ||
		launcher.sort == nullptr ||
		launcher.size_sort_storage == nullptr
	)
	{
		throw std::logic_error(
			"top_selection_program_builder: No launcher for the element type "
			"of the input."
		);
	}

	return std::make_shared<top_selection_program>(std::move(plan), launcher);
}

} // namespace cuda
} // namespace rexlib
