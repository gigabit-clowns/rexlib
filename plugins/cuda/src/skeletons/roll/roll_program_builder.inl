// SPDX-License-Identifier: GPL-3.0-only

#include "roll_program_builder.hpp"

#include "roll_program.hpp"

#include "../../programs/assignment/copy/copy_launch_table.hpp"

#include <rexlib/core/dispatch/roll_axis_shift.hpp>
#include <rexlib/core/dispatch/roll_layout_plan.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename ShiftPolicy>
inline
std::vector<kernel_layout>
roll_program_builder<Op, ShiftPolicy>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto axes =
		accessors_type::get_named_axes(operation.get_parameters());

	const auto &output = output_descriptors[0];
	std::vector<std::size_t> extents;
	output.get_layout().get_extents(extents);

	std::vector<roll_axis_shift> shifts;
	shifts.reserve(axes.size());
	for (const auto axis : axes)
	{
		shifts.emplace_back(axis, ShiftPolicy::shift_amount(extents[axis]));
	}

	roll_layout_plan plan(output, input_descriptors[0], make_span(shifts));

	const auto element_size = get_size(output.get_data_type());
	const std::array<std::size_t, 2> element_sizes = {{
		element_size,
		element_size
	}};

	std::vector<kernel_layout> result;
	for (const auto &block : plan.get_blocks())
	{
		result.emplace_back(block, make_span(element_sizes));
	}
	return result;
}

template <typename Op, typename ShiftPolicy>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program> roll_program_builder<Op, ShiftPolicy>::make_program(
	const Op& /*operation*/,
	std::vector<kernel_layout> &blocks,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	static_assert(
		sizeof...(Outs) == 1 && sizeof...(Ins) == 1,
		"A roll has one output and one input."
	);
	using output_type = typename type_list_element<
		0, type_list<Outs...>
	>::type;
	using input_type = typename type_list_element<
		0, type_list<Ins...>
	>::type;
	static_assert(
		std::is_same<output_type, input_type>::value,
		"A roll moves elements without converting them."
	);

	const auto type =
		static_cast<std::size_t>(numerical_type_of<output_type>::value);
	const auto launcher = copy_launchers[type][type];
	if (launcher == nullptr)
	{
		throw std::logic_error(
			"roll_program_builder: No copy kernel for the element type of "
			"the operands."
		);
	}

	return std::make_shared<roll_program>(std::move(blocks), launcher);
}

} // namespace cuda
} // namespace rexlib
