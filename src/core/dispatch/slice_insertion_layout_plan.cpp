// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>

#include <core/layout/accumulation_frame.hpp>
#include <core/layout/batch_frame.hpp>
#include <core/layout/operand_core.hpp>

#include <rexlib/core/layout/joint_layout_build_flags.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <vector>

namespace rexlib
{

namespace
{

using axis_list = std::vector<std::size_t>;

/**
 * @brief Tell whether an input that belongs to an image steps along an
 * axis of a frame.
 *
 * The inputs of an image are the slices and the ones after them, but for
 * the transforms and what belongs to a shift.
 */
bool steps_with_images(
	const batch_frame &frame,
	std::size_t input_count,
	std::size_t transform_input,
	span<const std::size_t> shift_inputs,
	std::size_t axis
)
{
	bool result = false;
	for (std::size_t i = 2; i < input_count; ++i)
	{
		const auto of_shift =
			std::find(shift_inputs.begin(), shift_inputs.end(), i) !=
			shift_inputs.end();
		if (i != transform_input && !of_shift)
		{
			result = result || frame.get_operand(i).steps(axis);
		}
	}
	return result;
}

/**
 * @brief Build the layout of the first operands of a frame over a group of
 * axes, traversed with the last axis fastest.
 *
 * A layout built without reordering traverses its first axis fastest, so
 * it is built over the reversed list.
 */
joint_layout build_group_layout(
	const batch_frame &frame,
	const axis_list &ascending_axes,
	std::size_t operand_count,
	bool placed
)
{
	const axis_list axes(ascending_axes.rbegin(), ascending_axes.rend());
	const auto extents = frame.select_extents(make_span(axes));
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	for (std::size_t i = 0; i < operand_count; ++i)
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

	return builder.build(joint_layout_build_flags());
}

/**
 * @brief Get the extents of the axes of a core.
 */
std::vector<std::size_t> core_extents(const operand_core &core)
{
	std::vector<std::size_t> result;
	result.reserve(core.get_rank());
	for (std::size_t axis = 0; axis < core.get_rank(); ++axis)
	{
		result.push_back(core.get_extent(axis));
	}
	return result;
}

/**
 * @brief Get the strides of the axes of a core.
 */
std::vector<std::ptrdiff_t> core_strides(const operand_core &core)
{
	std::vector<std::ptrdiff_t> result;
	result.reserve(core.get_rank());
	for (std::size_t axis = 0; axis < core.get_rank(); ++axis)
	{
		result.push_back(core.get_stride(axis));
	}
	return result;
}

} // anonymous namespace

slice_insertion_layout_plan::slice_insertion_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks,
	std::size_t transform_input,
	span<const std::size_t> shift_inputs
)
{
	REXLIB_ASSERT(output_descriptors.size() == 2);
	REXLIB_ASSERT(input_descriptors.size() >= 3);
	REXLIB_ASSERT(transform_input < input_descriptors.size());

	const auto input_count = input_descriptors.size();
	const auto output_count = output_descriptors.size();
	const auto frame = make_accumulation_frame(
		output_descriptors, input_descriptors, input_core_ranks
	);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		const auto &core = frame.get_operand(i).get_core();
		m_input_core_extents.push_back(core_extents(core));
		m_input_core_strides.push_back(core_strides(core));
	}
	for (std::size_t o = 0; o < output_count; ++o)
	{
		const auto &core = frame.get_operand(input_count + o).get_core();
		m_output_core_extents.push_back(core_extents(core));
		m_output_core_strides.push_back(core_strides(core));
	}

	m_volume_extent = frame.get_operand(0).get_core().get_extent(0);
	m_slice_extent = frame.get_operand(2).get_core().get_extent(0);

	const auto &accumulator = frame.get_operand(0);
	const auto &transforms = frame.get_operand(transform_input);
	axis_list kept_axes;
	axis_list slice_axes;
	axis_list image_axes;
	axis_list shift_axes;
	for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
	{
		const auto extent = frame.get_extent(axis);
		if (extent == 1)
		{
			continue;
		}

		if (accumulator.spans(axis) || accumulator.get_extent(axis) == 0)
		{
			kept_axes.push_back(axis);
		}
		else if (extent == 0 || transforms.steps(axis))
		{
			slice_axes.push_back(axis);
		}
		else if (
			steps_with_images(
				frame, input_count, transform_input, shift_inputs, axis
			)
		)
		{
			image_axes.push_back(axis);
		}
		else
		{
			shift_axes.push_back(axis);
		}
	}

	m_kept_layout =
		build_group_layout(frame, kept_axes, input_count + output_count, true);
	m_slice_layout = build_group_layout(frame, slice_axes, input_count, false);
	m_image_layout = build_group_layout(frame, image_axes, input_count, false);
	m_shift_layout = build_group_layout(frame, shift_axes, input_count, false);
	m_kept_count = m_kept_layout.compute_element_count();
	m_slice_count = m_slice_layout.compute_element_count();
	m_image_count = m_image_layout.compute_element_count();
	m_shift_count = m_shift_layout.compute_element_count();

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

span<const std::size_t> slice_insertion_layout_plan::get_output_core_extents(
	std::size_t output
) const noexcept
{
	return make_span(m_output_core_extents[output]);
}

span<const std::ptrdiff_t>
slice_insertion_layout_plan::get_output_core_strides(
	std::size_t output
) const noexcept
{
	return make_span(m_output_core_strides[output]);
}

span<const std::size_t> slice_insertion_layout_plan::get_input_core_extents(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_extents[input]);
}

span<const std::ptrdiff_t> slice_insertion_layout_plan::get_input_core_strides(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_strides[input]);
}

const joint_layout&
slice_insertion_layout_plan::get_kept_layout() const noexcept
{
	return m_kept_layout;
}

const joint_layout&
slice_insertion_layout_plan::get_slice_layout() const noexcept
{
	return m_slice_layout;
}

const joint_layout&
slice_insertion_layout_plan::get_image_layout() const noexcept
{
	return m_image_layout;
}

const joint_layout&
slice_insertion_layout_plan::get_shift_layout() const noexcept
{
	return m_shift_layout;
}

std::size_t slice_insertion_layout_plan::get_kept_count() const noexcept
{
	return m_kept_count;
}

std::size_t slice_insertion_layout_plan::get_slice_count() const noexcept
{
	return m_slice_count;
}

std::size_t slice_insertion_layout_plan::get_image_count() const noexcept
{
	return m_image_count;
}

std::size_t slice_insertion_layout_plan::get_shift_count() const noexcept
{
	return m_shift_count;
}

bool slice_insertion_layout_plan::output_matches_accumulator(
	std::size_t output
) const noexcept
{
	return m_output_matches_accumulator[output];
}

} // namespace rexlib
