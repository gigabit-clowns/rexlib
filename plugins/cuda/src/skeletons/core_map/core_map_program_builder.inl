// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_program_builder.hpp"
#include "core_map_build_context.hpp"
#include "core_map_program.hpp"

#include "../batched_core/make_batched_core_layout_plan.hpp"

#include "../../dispatch/pivot_type_index.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename Op, typename Launchers, typename Arguments>
inline
backend_priority
core_map_program_builder<Op, Launchers, Arguments>::get_suitability(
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

	// The base checked that the operation is Op.
	const auto plan = make_batched_core_layout_plan(
		static_cast<const Op&>(operation),
		output_descriptors,
		input_descriptors
	);
	return can_walk_cores(
		plan,
		output_descriptors.size(),
		input_descriptors.size()
	) ? result : backend_priority::unsupported;
}

template <typename Op, typename Launchers, typename Arguments>
inline
core_map_plan core_map_program_builder<Op, Launchers, Arguments>::make_plan(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
) const
{
	const auto plan = make_batched_core_layout_plan(
		operation,
		output_descriptors,
		input_descriptors
	);
	std::vector<std::size_t> output_element_sizes;
	for (const auto &descriptor : output_descriptors)
	{
		output_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}
	std::vector<std::size_t> input_element_sizes;
	for (const auto &descriptor : input_descriptors)
	{
		input_element_sizes.push_back(get_size(descriptor.get_data_type()));
	}

	return core_map_plan(
		plan,
		make_span(output_element_sizes),
		make_span(input_element_sizes)
	);
}

template <typename Op, typename Launchers, typename Arguments>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
core_map_program_builder<Op, Launchers, Arguments>::make_program(
	const Op &operation,
	core_map_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue &queue,
	program_cache *cache
) const
{
	const auto binder = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<Outs...>,
			type_list<Ins...>
		>::value
	];
	if (binder == nullptr)
	{
		throw std::logic_error(
			"core_map_program_builder: No launcher for the element types of "
			"the operands."
		);
	}

	core_map_build_context context(plan, queue, cache);
	auto launcher = binder(Arguments()(operation, context));
	return std::make_shared<
		core_map_program<sizeof...(Outs), sizeof...(Ins)>
	>(std::move(plan), std::move(launcher), context.take_tables());
}

} // namespace cuda
} // namespace rexlib
