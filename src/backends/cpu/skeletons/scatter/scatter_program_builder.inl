// SPDX-License-Identifier: GPL-3.0-only

#include "scatter_program_builder.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/skeletons/scatter/scatter_loop_functor.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Op,
	typename Reducer,
	template <typename...> class Support
>
scan_layout_plan scatter_program_builder<Op, Reducer, Support>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto axes =
		accessors_type::get_named_axes(operation.get_parameters());

	const std::array<operand_descriptor, 3> planned_inputs = {{
		input_descriptors[0],
		input_descriptors[2],
		input_descriptors[1]
	}};
	return scan_layout_plan(
		output_descriptors,
		make_span(planned_inputs),
		axes[0],
		REXLIB_MINIMUM_SCAN_SLAB_SIZE
	);
}

template <
	typename Op,
	typename Reducer,
	template <typename...> class Support
>
template <typename T>
std::shared_ptr<program>
scatter_program_builder<Op, Reducer, Support>::make_program(
	const Op& /*operation*/,
	scan_layout_plan &plan,
	type_list<T> output_element_types,
	type_list<T, std::int64_t, T> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto minimum_block_count =
		std::max<std::size_t>(REXLIB_MINIMUM_SCAN_BLOCK_BYTES / sizeof(T), 1);
	return make_functor_program(
		scatter_loop_functor<Reducer, T>(
			std::move(plan),
			minimum_block_count
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
