// SPDX-License-Identifier: GPL-3.0-only

#include "slice_insertion_layout_plan.hpp"

#include <backends/cpu/loops/layouts/batch_frame.hpp>

#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

namespace rexlib
{
namespace cpu
{

slice_insertion_layout_plan::slice_insertion_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks
)
{
	REXLIB_ASSERT(output_descriptors.size() == 2);
	REXLIB_ASSERT(input_descriptors.size() == input_core_ranks.size());
	REXLIB_ASSERT(input_descriptors.size() >= 3);

	const auto input_count = input_descriptors.size();
	const auto output_count = output_descriptors.size();
	std::vector<strided_layout> layouts;
	std::vector<std::size_t> core_ranks;
	layouts.reserve(input_count + output_count);
	core_ranks.reserve(input_count + output_count);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		layouts.push_back(input_descriptors[i].get_layout());
		core_ranks.push_back(input_core_ranks[i]);
	}
	for (const auto &descriptor : output_descriptors)
	{
		layouts.push_back(descriptor.get_layout());
		core_ranks.push_back(3);
	}

	const batch_frame frame(make_span(layouts), make_span(core_ranks));
	for (std::size_t i = 0; i < input_count; ++i)
	{
		m_input_cores.push_back(frame.get_operand(i).get_core());
	}
	for (std::size_t o = 0; o < output_count; ++o)
	{
		m_output_cores.push_back(
			frame.get_operand(input_count + o).get_core()
		);
	}

	m_volume_extent = m_input_cores[0].get_extent(0);
	m_slice_extent = m_input_cores[2].get_extent(0);

	// An axis the accumulators lack, or hold with an extent of one, is
	// reduced into them.
	const auto &accumulator = frame.get_operand(0);
	std::vector<std::size_t> kept_axes;
	std::vector<std::size_t> reduced_axes;
	for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
	{
		if (frame.get_extent(axis) > 1 && !accumulator.spans(axis))
		{
			reduced_axes.push_back(axis);
		}
		else
		{
			kept_axes.push_back(axis);
		}
	}

	const auto kept_extents = frame.select_extents(make_span(kept_axes));
	const auto reduced_extents = frame.select_extents(make_span(reduced_axes));
	joint_layout_builder kept_builder;
	joint_layout_builder reduced_builder;
	kept_builder.set_extents(make_span(kept_extents));
	reduced_builder.set_extents(make_span(reduced_extents));

	for (std::size_t i = 0; i < input_count; ++i)
	{
		frame.add_operand(kept_builder, i, make_span(kept_axes));
		frame.add_displacement(reduced_builder, i, make_span(reduced_axes));
	}
	for (std::size_t o = 0; o < output_count; ++o)
	{
		frame.add_operand(kept_builder, input_count + o, make_span(kept_axes));
	}

	m_kept_layout = kept_builder.build();
	m_reduced_layout = reduced_builder.build();
	m_kept_count = m_kept_layout.compute_element_count();
	m_reduced_count = m_reduced_layout.compute_element_count();

	for (std::size_t o = 0; o < output_count; ++o)
	{
		m_output_matches_accumulator.push_back(
			output_descriptors[o].get_layout() ==
			input_descriptors[o].get_layout()
		);
	}
}

std::size_t slice_insertion_layout_plan::get_volume_extent() const noexcept
{
	return m_volume_extent;
}

std::size_t slice_insertion_layout_plan::get_slice_extent() const noexcept
{
	return m_slice_extent;
}

const operand_core& slice_insertion_layout_plan::get_output_core(
	std::size_t output
) const noexcept
{
	return m_output_cores[output];
}

const operand_core& slice_insertion_layout_plan::get_input_core(
	std::size_t input
) const noexcept
{
	return m_input_cores[input];
}

const joint_layout&
slice_insertion_layout_plan::get_kept_layout() const noexcept
{
	return m_kept_layout;
}

const joint_layout&
slice_insertion_layout_plan::get_reduced_layout() const noexcept
{
	return m_reduced_layout;
}

std::size_t slice_insertion_layout_plan::get_kept_count() const noexcept
{
	return m_kept_count;
}

std::size_t slice_insertion_layout_plan::get_reduced_count() const noexcept
{
	return m_reduced_count;
}

bool slice_insertion_layout_plan::output_matches_accumulator(
	std::size_t output
) const noexcept
{
	return m_output_matches_accumulator[output];
}

} // namespace cpu
} // namespace rexlib
