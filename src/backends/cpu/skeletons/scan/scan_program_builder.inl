// SPDX-License-Identifier: GPL-3.0-only

#include "scan_program_builder.hpp"

#include <backends/cpu/config.hpp>
#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/skeletons/scan/scan_kernel.hpp>
#include <backends/cpu/skeletons/scan/scan_loop_functor.hpp>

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
	typename Reducer,
	template <typename...> class Support
>
scan_layout_plan scan_program_builder<Op, Reducer, Support>::make_plan(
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
	typename Reducer,
	template <typename...> class Support
>
template <typename Out, typename In>
std::shared_ptr<program>
scan_program_builder<Op, Reducer, Support>::make_program(
	const Op& /*operation*/,
	scan_layout_plan &plan,
	type_list<Out> output_element_types,
	type_list<In> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto minimum_block_count =
		std::max<std::size_t>(REXLIB_MINIMUM_SCAN_BLOCK_BYTES / sizeof(Out), 1);
	return make_functor_program(
		scan_loop_functor<Reducer, Out, In>(
			scan_kernel<Reducer>(),
			std::move(plan),
			minimum_block_count
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
