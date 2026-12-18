// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_program_builder.hpp"

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <array>
#include <cstring>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cuda
{

template <
	typename Op,
	typename Transfer,
	typename Statistic,
	typename RowsLaunchers
>
inline
backend_priority
slice_matching_program_builder<
	Op,
	Transfer,
	Statistic,
	RowsLaunchers
>::get_suitability(
	const operation &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	command_queue &queue
) const
{
	const auto result = base_type::get_suitability(
		operation,
		output_descriptors,
		input_descriptors,
		queue
	);
	if (result == backend_priority::unsupported)
	{
		return result;
	}

	// The base checked that the operation is an Op.
	const auto &matching = static_cast<const Op&>(operation);
	const auto build = make_plan(
		matching,
		output_descriptors,
		input_descriptors
	);
	return can_match_slices(matching.get_window(), build)
		? result
		: backend_priority::unsupported;
}

template <
	typename Op,
	typename Transfer,
	typename Statistic,
	typename RowsLaunchers
>
inline
slice_matching_build
slice_matching_program_builder<
	Op,
	Transfer,
	Statistic,
	RowsLaunchers
>::make_plan(
	const Op& /*operation*/,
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

	// The marks belong to a hypothesis, as the shifts do.
	const slice_matching_inputs inputs = Statistic::inputs;
	const std::array<std::size_t, 2> shift_inputs = {{
		inputs.shift,
		inputs.mark
	}};
	const slice_matching_layout_plan plan(
		output_descriptors,
		input_descriptors,
		make_span(core_ranks),
		inputs.image,
		inputs.volume,
		inputs.transform,
		make_span(shift_inputs)
	);
	const slice_matching_statistic statistic{
		inputs,
		Statistic::skipping_mark,
		&Statistic::find
	};
	return make_slice_matching_build(
		plan,
		statistic,
		output_descriptors,
		input_descriptors
	);
}

template <
	typename Op,
	typename Transfer,
	typename Statistic,
	typename RowsLaunchers
>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
slice_matching_program_builder<
	Op,
	Transfer,
	Statistic,
	RowsLaunchers
>::make_program(
	const Op &operation,
	slice_matching_build &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue &queue,
	program_cache *cache
) const
{
	// The outputs are of the real type.
	using real_type = typename type_list_element<0, type_list<Outs...>>::type;
	const auto rows = RowsLaunchers::find(numerical_type_of<real_type>::value);
	if (rows == nullptr)
	{
		throw std::logic_error(
			"slice_matching_program_builder: No row side for the element "
			"types of the operands."
		);
	}

	const auto parameters = Transfer::make_parameters(
		operation,
		static_cast<std::size_t>(plan.operands.slice_extent)
	);
	std::vector<unsigned char> bytes(sizeof(parameters));
	std::memcpy(bytes.data(), &parameters, sizeof(parameters));

	return make_slice_matching_program(
		operation.get_window(),
		operation.get_weight_precision(),
		plan,
		rows,
		std::move(bytes),
		queue,
		cache
	);
}

} // namespace cuda
} // namespace rexlib
