// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_program_builder.hpp"

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volumes.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/hardware/functor_program.hpp>

#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <array>
#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

template <typename Op, typename Transfer, typename Statistic>
inline
prepared_volume_plan<slice_matching_layout_plan>
slice_matching_program_builder<Op, Transfer, Statistic>::make_plan(
	const Op&,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	using shape_rule_type = typename Op::shape_rule_type;
	const auto cores =
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores();

	std::array<std::size_t, Op::input_operand_count> core_ranks{};
	for (std::size_t i = 0; i < core_ranks.size(); ++i)
	{
		core_ranks[i] = cores[i].get_slots().size();
	}

	const std::array<std::size_t, 2> shift_inputs = {{
		Statistic::shift_index,
		Statistic::mark_index
	}};
	return {
		slice_matching_layout_plan(
			output_descriptors,
			input_descriptors,
			make_span(core_ranks),
			Statistic::image_index,
			Statistic::volume_index,
			Statistic::transform_index,
			make_span(shift_inputs)
		),
		input_descriptors[Statistic::volume_index]
	};
}

template <typename Op, typename Transfer, typename Statistic>
template <typename... Outs, typename... Ins>
std::shared_ptr<program>
slice_matching_program_builder<Op, Transfer, Statistic>::make_program(
	const Op &operation,
	prepared_volume_plan<slice_matching_layout_plan> &plan,
	type_list<Outs...> output_element_types,
	type_list<Ins...> input_element_types,
	command_queue& /*queue*/,
	program_cache *cache
) const
{
	using real_type = typename type_list_element<0, type_list<Outs...>>::type;
	const auto parameters =
		Transfer::make_parameters(operation, plan.layout.get_slice_extent());
	return make_functor_program(
		slice_matching_functor<real_type, Transfer, Statistic>(
			std::move(plan.layout),
			std::move(plan.volume),
			find_prepared_slice_volumes<real_type>(cache),
			operation.get_window(),
			parameters,
			slice_matching_tuning()
		),
		output_element_types,
		input_element_types
	);
}

} // namespace cpu
} // namespace rexlib
