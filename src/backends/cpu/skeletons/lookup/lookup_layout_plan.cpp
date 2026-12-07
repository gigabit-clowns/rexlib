// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/lookup/lookup_layout_plan.hpp>

#include <backends/cpu/skeletons/batched_core/own_core.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rexlib
{
namespace cpu
{

lookup_layout_plan::lookup_layout_plan(
	const core_frame &frame,
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const core_dimensions_descriptor> input_cores,
	core_placement placement,
	span<const std::size_t> core_inputs
)
	: m_input_cores(input_descriptors.size())
{
	if (output_descriptors.empty())
	{
		throw std::invalid_argument(
			"lookup_layout_plan: At least one output operand is needed."
		);
	}
	if (input_cores.size() != input_descriptors.size())
	{
		throw std::invalid_argument(
			"lookup_layout_plan: Every input operand needs a core, and only "
			"they do."
		);
	}

	joint_layout_builder builder;
	builder.set_extents(frame.get_frame_extents());
	for (const auto &descriptor : output_descriptors)
	{
		builder.add_operand(frame.align(descriptor.get_layout(), true));
	}
	for (std::size_t i = 0; i < input_descriptors.size(); ++i)
	{
		const auto &layout = input_descriptors[i].get_layout();
		const auto walked = std::find(
			core_inputs.begin(),
			core_inputs.end(),
			i
		) != core_inputs.end();
		if (walked)
		{
			builder.add_operand(
				frame.align(layout, !input_cores[i].is_empty())
			);
		}
		else
		{
			const auto batch = split_own_core(
				frame,
				layout,
				input_cores[i],
				placement,
				m_input_cores[i]
			);
			builder.add_operand(frame.align(batch, false));
		}
	}
	m_layout = builder.build();
}

const joint_layout& lookup_layout_plan::get_layout() const noexcept
{
	return m_layout;
}

joint_layout lookup_layout_plan::release_layout() noexcept
{
	return std::move(m_layout);
}

const operand_core&
lookup_layout_plan::get_input_core(std::size_t input) const noexcept
{
	return m_input_cores[input];
}

} // namespace cpu
} // namespace rexlib
