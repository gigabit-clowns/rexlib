// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_radial_average_program_builder.hpp"
#include "half_spectrum_radial_average_plan.hpp"
#include "half_spectrum_radial_average_program.hpp"

#include "../../../config.hpp"
#include "../../../dispatch/pivot_type_index.hpp"
#include "../../../skeletons/batched_core/make_batched_core_layout_plan.hpp"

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

template <typename Op, typename Launchers>
inline
batched_core_plan
half_spectrum_radial_average_program_builder<Op, Launchers>::make_plan(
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
	return batched_core_plan(
		plan,
		make_span(output_element_sizes),
		make_span(input_element_sizes)
	);
}

template <typename Op, typename Launchers>
template <typename... Outs, typename... Ins>
inline
std::shared_ptr<program>
half_spectrum_radial_average_program_builder<Op, Launchers>::make_program(
	const Op& /*operation*/,
	batched_core_plan &plan,
	type_list<Outs...> /*output_element_types*/,
	type_list<Ins...> /*input_element_types*/,
	command_queue& /*queue*/,
	program_cache* /*cache*/
) const
{
	const auto launcher = Launchers::get()[
		pivot_type_index<
			typename Op::type_rule_type,
			type_list<Outs...>,
			type_list<Ins...>
		>::value
	];
	if (launcher.sum_slabs == nullptr)
	{
		throw std::logic_error(
			"half_spectrum_radial_average_program_builder: No launcher for "
			"the element types of the operands."
		);
	}

	constexpr std::size_t input_count = sizeof...(Ins);
	return std::make_shared<half_spectrum_radial_average_program<input_count>>(
		half_spectrum_radial_average_plan<input_count>(
			std::move(plan),
			launcher.partial_size,
			REXLIB_CUDA_HALF_SPECTRUM_RADIAL_SCRATCH_BYTES
		),
		launcher
	);
}

} // namespace cuda
} // namespace rexlib
