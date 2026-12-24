// SPDX-License-Identifier: GPL-3.0-only

#include "sort_program_builder.hpp"

#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/skeletons/sort/sort_loop_functor.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <cstddef>
#include <limits>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Op,
	typename Order,
	template <typename> class Entry,
	template <typename...> class Support
>
scan_layout_plan sort_program_builder<Op, Order, Entry, Support>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto axes =
		accessors_type::get_named_axes(operation.get_parameters());

	return scan_layout_plan(
		output_descriptors,
		input_descriptors,
		axes[0],
		std::numeric_limits<std::size_t>::max()
	);
}

template <
	typename Op,
	typename Order,
	template <typename> class Entry,
	template <typename...> class Support
>
template <typename Out, typename In>
std::shared_ptr<program>
sort_program_builder<Op, Order, Entry, Support>::make_program(
	const Op& /*operation*/,
	scan_layout_plan &plan,
	type_list<Out> output_element_types,
	type_list<In> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	return make_functor_program(
		sort_loop_functor<Order, Entry, Out, In>(Order(), std::move(plan)),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
