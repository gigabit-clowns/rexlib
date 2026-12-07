// SPDX-License-Identifier: GPL-3.0-only

#include "top_selection_program_builder.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/skeletons/top_selection/top_selection_loop_functor.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Op,
	typename Order,
	template <typename...> class Support
>
scan_layout_plan top_selection_program_builder<Op, Order, Support>::make_plan(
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
		REXLIB_MINIMUM_SCAN_SLAB_SIZE
	);
}

template <
	typename Op,
	typename Order,
	template <typename...> class Support
>
template <typename T>
std::shared_ptr<program>
top_selection_program_builder<Op, Order, Support>::make_program(
	const Op& /*operation*/,
	scan_layout_plan &plan,
	type_list<T, std::int64_t> output_element_types,
	type_list<T> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto minimum_block_count =
		std::max<std::size_t>(REXLIB_MINIMUM_SCAN_BLOCK_BYTES / sizeof(T), 1);
	return make_functor_program(
		top_selection_loop_functor<Order, T>(
			Order(),
			std::move(plan),
			minimum_block_count
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
