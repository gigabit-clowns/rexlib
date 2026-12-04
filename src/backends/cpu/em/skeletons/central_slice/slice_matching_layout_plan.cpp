// SPDX-License-Identifier: GPL-3.0-only

#include "slice_matching_layout_plan.hpp"

#include <backends/cpu/loops/layouts/batch_frame.hpp>
#include <backends/cpu/loops/layouts/batch_prefix.hpp>
#include <backends/cpu/loops/layouts/index_operands.hpp>

#include <rexlib/core/layout/joint_layout_build_flags.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

namespace
{

REXLIB_CONST_CONSTEXPR std::size_t score_input = 0;
REXLIB_CONST_CONSTEXPR std::size_t image_input = 1;
REXLIB_CONST_CONSTEXPR std::size_t volume_input = 2;
REXLIB_CONST_CONSTEXPR std::size_t transform_input = 3;
REXLIB_CONST_CONSTEXPR std::size_t shift_input = 4;

using axis_list = std::vector<std::size_t>;

/**
 * @brief Make the operand whose offset is the row-major index over some
 * axes of a frame.
 */
batch_prefix make_index(const batch_frame &frame, const axis_list &counted)
{
	std::vector<std::size_t> frame_extents(frame.get_rank());
	for (std::size_t axis = 0; axis < frame_extents.size(); ++axis)
	{
		frame_extents[axis] = frame.get_extent(axis);
	}

	std::vector<std::size_t> extents(frame.get_rank(), 1);
	for (const auto axis : counted)
	{
		extents[axis] = frame_extents[axis];
	}

	return batch_prefix(
		operand_core(),
		std::move(extents),
		make_row_major_strides(make_span(frame_extents), make_span(counted)),
		0
	);
}

/**
 * @brief Reverse a list of axes.
 *
 * A layout built without reordering traverses its first axis fastest, so
 * one built over the reversed list traverses the last axis fastest.
 */
axis_list reverse(const axis_list &axes)
{
	return axis_list(axes.rbegin(), axes.rend());
}

/**
 * @brief Build the layout of a group of axes: the operands of the frame
 * and then the indices, traversed with the last axis fastest.
 */
joint_layout build_group_layout(
	const batch_frame &frame,
	const axis_list &ascending_axes,
	bool placed,
	const std::vector<batch_prefix> &indices
)
{
	const auto axes = reverse(ascending_axes);
	const auto extents = frame.select_extents(make_span(axes));
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	for (std::size_t i = 0; i < frame.get_operand_count(); ++i)
	{
		if (placed)
		{
			frame.add_operand(builder, i, make_span(axes));
		}
		else
		{
			frame.add_displacement(builder, i, make_span(axes));
		}
	}
	for (const auto &index : indices)
	{
		const auto strides = index.select_strides(make_span(axes));
		builder.add_operand(make_span(extents), make_span(strides), 0);
	}

	return builder.build(joint_layout_build_flags());
}

} // anonymous namespace

slice_matching_layout_plan::slice_matching_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks
)
{
	REXLIB_ASSERT(output_descriptors.size() == 1);
	REXLIB_ASSERT(input_descriptors.size() == input_core_ranks.size());
	REXLIB_ASSERT(input_descriptors.size() > shift_input);

	const auto input_count = input_descriptors.size();
	std::vector<strided_layout> layouts;
	std::vector<std::size_t> core_ranks;
	layouts.reserve(input_count + 1);
	core_ranks.reserve(input_count + 1);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		layouts.push_back(input_descriptors[i].get_layout());
		core_ranks.push_back(input_core_ranks[i]);
	}
	layouts.push_back(output_descriptors[0].get_layout());
	core_ranks.push_back(0);

	const batch_frame frame(make_span(layouts), make_span(core_ranks));
	for (std::size_t i = 0; i < input_count; ++i)
	{
		m_input_cores.push_back(frame.get_operand(i).get_core());
	}

	const auto &scores = frame.get_operand(score_input);
	const auto &volumes = frame.get_operand(volume_input);
	const auto &transforms = frame.get_operand(transform_input);
	axis_list kept_slice_axes;
	axis_list reduced_slice_axes;
	axis_list image_axes;
	axis_list shift_axes;
	axis_list element_axes;
	for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
	{
		if (frame.get_extent(axis) < 2)
		{
			continue;
		}

		const auto kept = scores.spans(axis);
		if (volumes.steps(axis) || transforms.steps(axis))
		{
			(kept ? kept_slice_axes : reduced_slice_axes).push_back(axis);
			continue;
		}

		auto of_image = frame.get_operand(image_input).steps(axis);
		for (auto i = shift_input + 1; i < input_count; ++i)
		{
			of_image = of_image || frame.get_operand(i).steps(axis);
		}
		(of_image ? image_axes : shift_axes).push_back(axis);
		if (kept)
		{
			element_axes.push_back(axis);
		}
	}

	std::vector<axis_list> input_axes(input_count);
	std::vector<batch_prefix> indices;
	indices.reserve(input_count + 1);
	indices.push_back(make_index(frame, element_axes));
	for (std::size_t i = 0; i < input_count; ++i)
	{
		for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
		{
			if (frame.get_operand(i).steps(axis))
			{
				input_axes[i].push_back(axis);
			}
		}
		indices.push_back(make_index(frame, input_axes[i]));
	}

	m_kept_slice_layout =
		build_group_layout(frame, kept_slice_axes, true, indices);
	m_reduced_slice_layout =
		build_group_layout(frame, reduced_slice_axes, false, indices);
	m_image_layout = build_group_layout(frame, image_axes, false, indices);
	m_shift_layout = build_group_layout(frame, shift_axes, false, indices);

	const auto traversed_axes = reverse(element_axes);
	const auto element_extents =
		frame.select_extents(make_span(traversed_axes));
	joint_layout_builder element_builder;
	element_builder.set_extents(make_span(element_extents));
	frame.add_displacement(
		element_builder,
		score_input,
		make_span(traversed_axes)
	);
	frame.add_displacement(
		element_builder,
		input_count,
		make_span(traversed_axes)
	);
	m_element_layout = element_builder.build(joint_layout_build_flags());

	m_input_layouts.reserve(input_count);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		const auto axes = reverse(input_axes[i]);
		const auto extents = frame.select_extents(make_span(axes));
		joint_layout_builder builder;
		builder.set_extents(make_span(extents));
		frame.add_operand(builder, i, make_span(axes));
		m_input_layouts.push_back(builder.build(joint_layout_build_flags()));
	}
}

std::size_t slice_matching_layout_plan::get_volume_extent() const noexcept
{
	return m_input_cores[volume_input].get_extent(0);
}

std::size_t slice_matching_layout_plan::get_slice_extent() const noexcept
{
	return m_input_cores[image_input].get_extent(0);
}

std::size_t slice_matching_layout_plan::get_input_count() const noexcept
{
	return m_input_cores.size();
}

const operand_core& slice_matching_layout_plan::get_input_core(
	std::size_t input
) const noexcept
{
	return m_input_cores[input];
}

const joint_layout&
slice_matching_layout_plan::get_kept_slice_layout() const noexcept
{
	return m_kept_slice_layout;
}

const joint_layout&
slice_matching_layout_plan::get_reduced_slice_layout() const noexcept
{
	return m_reduced_slice_layout;
}

const joint_layout&
slice_matching_layout_plan::get_image_layout() const noexcept
{
	return m_image_layout;
}

const joint_layout&
slice_matching_layout_plan::get_shift_layout() const noexcept
{
	return m_shift_layout;
}

const joint_layout&
slice_matching_layout_plan::get_element_layout() const noexcept
{
	return m_element_layout;
}

const joint_layout& slice_matching_layout_plan::get_input_layout(
	std::size_t input
) const noexcept
{
	return m_input_layouts[input];
}

std::size_t slice_matching_layout_plan::get_output_operand() const noexcept
{
	return m_input_cores.size();
}

std::size_t slice_matching_layout_plan::get_element_operand() const noexcept
{
	return m_input_cores.size() + 1;
}

std::size_t slice_matching_layout_plan::get_index_operand(
	std::size_t input
) const noexcept
{
	return m_input_cores.size() + 2 + input;
}

} // namespace cpu
} // namespace rexlib
