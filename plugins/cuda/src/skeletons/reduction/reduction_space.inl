// SPDX-License-Identifier: GPL-3.0-only

#include "reduction_space.hpp"

#include <rexlib/core/dispatch/core_contraction.hpp>
#include <rexlib/core/dispatch/reduction_counter.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_accessors.hpp>
#include <rexlib/core/operation/shape_rule/shape_rule_descriptor_of.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

template <typename Op>
inline
reduction_layout_plan named_reduction_space::make_layouts(
	const Op &operation,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	bool counted
)
{
	using accessors_type =
		shape_rule_accessors<typename Op::shape_rule_type>;
	const auto &parameters = operation.get_parameters();
	const auto axes = accessors_type::get_named_axes(parameters);

	std::vector<std::vector<std::size_t>> counters;
	if (counted)
	{
		counters.push_back(make_reduction_counter(axes));
	}

	return reduction_layout_plan(
		output_descriptors,
		input_descriptors,
		axes,
		accessors_type::get_keep_dimensions(parameters),
		make_span(counters)
	);
}

template <typename Op>
inline
reduction_layout_plan core_contraction_space::make_layouts(
	const Op& /*operation*/,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	bool counted
)
{
	const core_contraction contraction(
		output_descriptors,
		input_descriptors,
		shape_rule_descriptor_of<typename Op::shape_rule_type>::get()
	);

	std::vector<std::vector<std::size_t>> counters;
	if (counted)
	{
		counters.push_back(make_reduction_counter(contraction.get_axes()));
	}

	return reduction_layout_plan(
		output_descriptors,
		contraction.get_inputs(),
		contraction.get_axes(),
		false,
		make_span(counters)
	);
}

} // namespace cuda
} // namespace rexlib
