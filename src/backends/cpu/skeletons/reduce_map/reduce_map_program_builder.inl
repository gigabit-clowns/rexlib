// SPDX-License-Identifier: GPL-3.0-only

#include "reduce_map_program_builder.hpp"

#include <backends/cpu/hardware/functor_program.hpp>
#include <backends/cpu/skeletons/reduce_map/reduce_map_loop_functor.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/hardware/program_scratch_requirement.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>

#include <array>
#include <type_traits>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <
	typename Op,
	template <typename...> class Statistics,
	typename ReductionKernelFactory,
	typename MapKernelFactory,
	template <typename...> class Support
>
reduce_map_layout_plan
reduce_map_program_builder<
	Op,
	Statistics,
	ReductionKernelFactory,
	MapKernelFactory,
	Support
>::make_plan(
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

template <
	typename Op,
	template <typename...> class Statistics,
	typename ReductionKernelFactory,
	typename MapKernelFactory,
	template <typename...> class Support
>
template <typename... Outs, typename... Ins>
std::shared_ptr<program>
reduce_map_program_builder<
	Op,
	Statistics,
	ReductionKernelFactory,
	MapKernelFactory,
	Support
>::make_program(
	const Op &operation,
	reduce_map_layout_plan &plan,
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	using statistics_type = typename Statistics<Ins...>::type;
	static_assert(
		std::is_trivially_copyable<statistics_type>::value,
		"The statistics are kept in a scratch buffer, so they are trivially "
		"copyable."
	);

	auto reduction = m_reduction_kernel_factory(
		operation,
		type_list<statistics_type>(),
		input_element_types
	);
	auto map = m_map_kernel_factory(
		operation,
		output_element_types,
		type_list<Ins..., statistics_type>()
	);

	const std::array<program_scratch_requirement, 1> scratch = {{
		program_scratch_requirement(
			plan.get_block_count() * sizeof(statistics_type),
			alignof(statistics_type),
			memory_resource_affinity::host
		)
	}};

	using loop_functor_type = reduce_map_loop_functor<
		decltype(reduction),
		decltype(map),
		statistics_type,
		type_list<Outs...>,
		type_list<Ins...>
	>;
	return make_functor_program(
		loop_functor_type(
			std::move(reduction),
			std::move(map),
			std::move(plan)
		),
		output_element_types,
		input_element_types,
		type_list<statistics_type>(),
		scratch
	);
}

} // namespace cpu
} // namespace rexlib
