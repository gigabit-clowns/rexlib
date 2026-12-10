// SPDX-License-Identifier: GPL-3.0-only

#include "elementwise_program_builder.hpp"

#include "elementwise_program.hpp"

#include "../../loops/index_operands.hpp"

#include <rexlib/core/layout/core_frame.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/core_placement.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>
#include <rexlib/core/operation/type_rule/type_pivot_source.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers, typename FunctorArguments>
inline
kernel_layout
elementwise_program_builder<Op, Launchers, FunctorArguments>::make_plan(
	const Op& /*operation*/,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	const auto &rule =
		shape_rule_descriptor_of<typename Op::shape_rule_type>::get();
	REXLIB_ASSERT(rule.get_placement() == core_placement::trailing);

	const auto output_cores = rule.get_output_cores();
	REXLIB_ASSERT(!output_cores[0].has_run());

	std::vector<std::size_t> output_extents;
	output_descriptors[0].get_layout().get_extents(output_extents);
	const auto core_rank = output_cores[0].get_slots().size();
	const auto frame = make_trailing_core_frame(output_extents, core_rank);

	joint_layout_builder layout_builder;
	std::vector<std::size_t> element_sizes;
	for (const auto &descriptor : output_descriptors)
	{
		layout_builder.add_operand(descriptor.get_layout());
		element_sizes.push_back(get_size(descriptor.get_data_type()));
	}
	const auto input_cores = rule.get_input_cores();
	for (std::size_t i = 0; i < input_descriptors.size(); ++i)
	{
		layout_builder.add_operand(
			frame.align(
				input_descriptors[i].get_layout(),
				!input_cores[i].is_empty()
			)
		);
		element_sizes.push_back(
			get_size(input_descriptors[i].get_data_type())
		);
	}

	// An index is an operand whose elements are one unit apart.
	add_index_operands(
		layout_builder,
		make_span(output_extents),
		core_rank,
		indexing_type()
	);
	element_sizes.resize(element_sizes.size() + indexing_type::count, 1);

	return kernel_layout(layout_builder.build(), make_span(element_sizes));
}

template <typename Op, typename Launchers, typename FunctorArguments>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
elementwise_program_builder<Op, Launchers, FunctorArguments>::make_program(
	const Op &operation,
	kernel_layout &layout,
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

	const auto launcher = Launchers::get()[
		static_cast<std::size_t>(numerical_type_of<pivot_type>::value)
	];
	if (launcher == nullptr)
	{
		throw std::logic_error(
			"elementwise_program_builder: No launcher for the element types "
			"of the operands."
		);
	}

	return std::make_shared<
		elementwise_program<
			sizeof...(Outs),
			sizeof...(Ins),
			indexing_type::count
		>
	>(std::move(layout), bind_launcher(launcher, operation));
}

template <typename Op, typename Launchers, typename FunctorArguments>
inline
typename elementwise_program_builder<Op, Launchers, FunctorArguments>
::bound_launcher_type
elementwise_program_builder<Op, Launchers, FunctorArguments>::bind_launcher(
	launcher_type launcher,
	const Op& /*operation*/
)
{
	return launcher;
}

template <typename Op, typename Launchers, typename FunctorArguments>
template <typename Arguments>
inline
typename elementwise_program_builder<Op, Launchers, FunctorArguments>
::bound_launcher_type
elementwise_program_builder<Op, Launchers, FunctorArguments>::bind_launcher(
	elementwise_launcher_binder<
		Arguments,
		Op::output_operand_count,
		Op::input_operand_count,
		indexing_type::count
	> binder,
	const Op &operation
)
{
	return binder(FunctorArguments()(operation));
}

} // namespace cuda
} // namespace rexlib
