// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_program_builder.hpp"

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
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

template <typename Op, typename SampleWeight, typename PrepareLaunchers>
inline
backend_priority
slice_insertion_program_builder<Op, SampleWeight, PrepareLaunchers>
	::get_suitability(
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
	const auto &insertion = static_cast<const Op&>(operation);
	const auto build = make_plan(
		insertion,
		output_descriptors,
		input_descriptors
	);
	return can_insert_slices(insertion.get_window(), build)
		? result
		: backend_priority::unsupported;
}

template <typename Op, typename SampleWeight, typename PrepareLaunchers>
inline
slice_insertion_build
slice_insertion_program_builder<Op, SampleWeight, PrepareLaunchers>::make_plan(
	const Op& /*operation*/,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	static_assert(
		Op::input_operand_count <= max_insertion_inputs,
		"An insertion takes at most max_insertion_inputs inputs."
	);
	using shape_rule_type = typename Op::shape_rule_type;
	const auto cores =
		shape_rule_descriptor_of<shape_rule_type>::get().get_input_cores();

	std::array<std::size_t, Op::input_operand_count> core_ranks{};
	for (std::size_t i = 0; i < core_ranks.size(); ++i)
	{
		core_ranks[i] = cores[i].get_slots().size();
	}

	const std::array<std::size_t, 2> shift_inputs = {{
		SampleWeight::shift_index,
		SampleWeight::weight_index
	}};
	const slice_insertion_layout_plan plan(
		output_descriptors,
		input_descriptors,
		make_span(core_ranks),
		SampleWeight::transform_index,
		make_span(shift_inputs)
	);
	return make_slice_insertion_build(
		plan,
		output_descriptors,
		input_descriptors
	);
}

template <typename Op, typename SampleWeight, typename PrepareLaunchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
slice_insertion_program_builder<Op, SampleWeight, PrepareLaunchers>
	::make_program(
		const Op &operation,
		slice_insertion_build &plan,
		type_list<Outs...> /*output_element_types*/,
		type_list<Ins...> /*input_element_types*/,
		command_queue &queue,
		program_cache *cache
	) const
{
	// The denominators are of the real type.
	using real_type = typename type_list_element<1, type_list<Outs...>>::type;
	const auto type = numerical_type_of<real_type>::value;
	const auto prepare = PrepareLaunchers::find(type);
	if (prepare == nullptr)
	{
		throw std::logic_error(
			"slice_insertion_program_builder: No prepare stage for the "
			"element types of the operands."
		);
	}

	const auto parameters = SampleWeight::make_parameters(
		operation,
		static_cast<std::size_t>(plan.operands.slice_extent)
	);
	std::vector<unsigned char> bytes(sizeof(parameters));
	std::memcpy(bytes.data(), &parameters, sizeof(parameters));

	return make_slice_insertion_program(
		operation.get_window(),
		plan,
		type,
		prepare,
		std::move(bytes),
		queue,
		cache
	);
}

} // namespace cuda
} // namespace rexlib
