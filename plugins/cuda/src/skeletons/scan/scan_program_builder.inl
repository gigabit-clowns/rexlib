// SPDX-License-Identifier: GPL-3.0-only

#include "scan_program_builder.hpp"

#include "scan_program.hpp"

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
scan_plan scan_program_builder<Op, Launchers>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	static_assert(
		Op::output_operand_count == 1 && Op::input_operand_count == 1,
		"A scan has one output and one input."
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

	return scan_plan(
		layouts,
		get_size(output_descriptors[0].get_data_type()),
		get_size(input_descriptors[0].get_data_type())
	);
}

template <typename Op, typename Launchers>
template <typename Out, typename In>
inline
std::shared_ptr<program> scan_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	scan_plan &plan,
	type_list<Out> /*output_element_types*/,
	type_list<In> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto &launcher = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<Out>,
			type_list<In>
		>::value
	];
	if (launcher.scan == nullptr || launcher.reduction.launch == nullptr)
	{
		throw std::logic_error(
			"scan_program_builder: No launcher for the element types of the "
			"operands."
		);
	}

	return std::make_shared<scan_program>(std::move(plan), launcher);
}

} // namespace cuda
} // namespace rexlib
