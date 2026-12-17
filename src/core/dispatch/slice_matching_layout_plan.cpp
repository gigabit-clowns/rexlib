// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>

#include <core/layout/accumulation_frame.hpp>
#include <core/layout/batch_frame.hpp>
#include <core/layout/batch_prefix.hpp>
#include <core/layout/operand_core.hpp>

#include <rexlib/core/layout/counter_layout.hpp>
#include <rexlib/core/layout/joint_layout_build_flags.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace rexlib
{

namespace
{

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

	std::vector<std::ptrdiff_t> strides;
	make_counter_layout(make_span(frame_extents), make_span(counted))
		.get_strides(strides);

	return batch_prefix(
		operand_core(),
		std::move(extents),
		std::move(strides),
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

/**
 * @brief Tell which inputs belong to an image: every input but the
 * accumulators, the volumes, the transforms and those of a shift.
 */
std::vector<unsigned char> find_image_inputs(
	std::size_t input_count,
	std::size_t accumulator_count,
	std::size_t volume_input,
	std::size_t transform_input,
	span<const std::size_t> shift_inputs
)
{
	std::vector<unsigned char> result(input_count, 1);
	std::fill_n(result.begin(), accumulator_count, 0);
	result[volume_input] = 0;
	result[transform_input] = 0;
	for (const auto input : shift_inputs)
	{
		result[input] = 0;
	}
	return result;
}

/**
 * @brief Tell whether one of the listed operands steps along an axis of a
 * frame.
 */
bool steps_with_any(
	const batch_frame &frame,
	const std::vector<unsigned char> &listed,
	std::size_t axis
)
{
	auto result = false;
	for (std::size_t i = 0; i < listed.size(); ++i)
	{
		result = result || (listed[i] && frame.get_operand(i).steps(axis));
	}
	return result;
}

/**
 * @brief List the axes of a frame along which an operand steps, in
 * ascending order.
 */
axis_list find_stepped_axes(const batch_frame &frame, std::size_t operand)
{
	axis_list result;
	for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
	{
		// An operand without elements along an axis has none at all.
		const auto &prefix = frame.get_operand(operand);
		if (prefix.steps(axis) || prefix.get_extent(axis) == 0)
		{
			result.push_back(axis);
		}
	}
	return result;
}

/**
 * @brief Build the layout of the first operands of a frame and of its
 * last ones, as many of each, displaced over a group of axes and traversed
 * with the last axis fastest.
 */
joint_layout build_element_layout(
	const batch_frame &frame,
	const axis_list &ascending_axes,
	std::size_t count
)
{
	const auto axes = reverse(ascending_axes);
	const auto extents = frame.select_extents(make_span(axes));
	const auto first_output = frame.get_operand_count() - count;
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	for (std::size_t i = 0; i < count; ++i)
	{
		frame.add_displacement(builder, i, make_span(axes));
	}
	for (std::size_t i = 0; i < count; ++i)
	{
		frame.add_displacement(builder, first_output + i, make_span(axes));
	}
	return builder.build(joint_layout_build_flags());
}

/**
 * @brief Count the samples of a core.
 */
std::size_t count_samples(const operand_core &core)
{
	std::size_t result = 1;
	for (std::size_t axis = 0; axis < core.get_rank(); ++axis)
	{
		result *= core.get_extent(axis);
	}
	return result;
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

/**
 * @brief Build the layout of one operand of a frame placed over a group
 * of axes, traversed with the last axis fastest.
 */
joint_layout build_operand_layout(
	const batch_frame &frame,
	const axis_list &ascending_axes,
	std::size_t operand
)
{
	const auto axes = reverse(ascending_axes);
	const auto extents = frame.select_extents(make_span(axes));
	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	frame.add_operand(builder, operand, make_span(axes));
	return builder.build(joint_layout_build_flags());
}

} // anonymous namespace

slice_matching_layout_plan::slice_matching_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> input_core_ranks,
	std::size_t image_input,
	std::size_t volume_input,
	std::size_t transform_input,
	span<const std::size_t> shift_inputs
)
	: m_element_size(0)
	, m_volume_extent(0)
	, m_slice_extent(0)
	, m_reduces_images(false)
{
	REXLIB_ASSERT(!output_descriptors.empty());
	REXLIB_ASSERT(image_input < input_descriptors.size());
	REXLIB_ASSERT(volume_input < input_descriptors.size());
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
	for (std::size_t i = 0; i < output_count; ++i)
	{
		const auto &core = frame.get_operand(input_count + i).get_core();
		m_output_core_extents.push_back(core_extents(core));
		m_output_core_strides.push_back(core_strides(core));
		m_element_size += count_samples(core);
	}

	m_volume_extent = m_input_core_extents[volume_input][0];
	m_slice_extent = m_input_core_extents[image_input][0];

	const auto image_inputs = find_image_inputs(
		input_count,
		output_count,
		volume_input,
		transform_input,
		shift_inputs
	);
	const auto &accumulators = frame.get_operand(0);
	const auto &volumes = frame.get_operand(volume_input);
	const auto &transforms = frame.get_operand(transform_input);
	axis_list kept_slice_axes;
	axis_list reduced_slice_axes;
	axis_list image_axes;
	axis_list shift_axes;
	axis_list element_axes;
	for (std::size_t axis = 0; axis < frame.get_rank(); ++axis)
	{
		const auto extent = frame.get_extent(axis);
		if (extent == 1)
		{
			continue;
		}

		// An axis without elements is one of the slices, whatever steps
		// along it: no slice is matched.
		const auto kept =
			accumulators.spans(axis) || accumulators.get_extent(axis) == 0;
		if (extent == 0 || volumes.steps(axis) || transforms.steps(axis))
		{
			(kept ? kept_slice_axes : reduced_slice_axes).push_back(axis);
			continue;
		}

		const auto of_image = steps_with_any(frame, image_inputs, axis);
		(of_image ? image_axes : shift_axes).push_back(axis);
		if (kept)
		{
			element_axes.push_back(axis);
		}
		else if (of_image)
		{
			m_reduces_images = true;
		}
	}

	std::vector<axis_list> input_axes(input_count);
	std::vector<batch_prefix> indices;
	indices.reserve(input_count + 1);
	indices.push_back(make_index(frame, element_axes));
	for (std::size_t i = 0; i < input_count; ++i)
	{
		input_axes[i] = find_stepped_axes(frame, i);
		indices.push_back(make_index(frame, input_axes[i]));
	}

	m_kept_slice_layout =
		build_group_layout(frame, kept_slice_axes, true, indices);
	m_reduced_slice_layout =
		build_group_layout(frame, reduced_slice_axes, false, indices);
	m_image_layout = build_group_layout(frame, image_axes, false, indices);
	m_shift_layout = build_group_layout(frame, shift_axes, false, indices);

	m_element_layout =
		build_element_layout(frame, element_axes, output_count);

	m_input_layouts.reserve(input_count);
	for (std::size_t i = 0; i < input_count; ++i)
	{
		m_input_layouts.push_back(
			build_operand_layout(frame, input_axes[i], i)
		);
	}
}

std::size_t slice_matching_layout_plan::get_volume_extent() const noexcept
{
	return m_volume_extent;
}

std::size_t slice_matching_layout_plan::get_slice_extent() const noexcept
{
	return m_slice_extent;
}

std::size_t slice_matching_layout_plan::get_input_count() const noexcept
{
	return m_input_core_extents.size();
}

std::size_t slice_matching_layout_plan::get_output_count() const noexcept
{
	return m_output_core_extents.size();
}

span<const std::size_t> slice_matching_layout_plan::get_output_core_extents(
	std::size_t output
) const noexcept
{
	return make_span(m_output_core_extents[output]);
}

span<const std::ptrdiff_t>
slice_matching_layout_plan::get_output_core_strides(
	std::size_t output
) const noexcept
{
	return make_span(m_output_core_strides[output]);
}

std::size_t slice_matching_layout_plan::get_element_size() const noexcept
{
	return m_element_size;
}

span<const std::size_t> slice_matching_layout_plan::get_input_core_extents(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_extents[input]);
}

span<const std::ptrdiff_t> slice_matching_layout_plan::get_input_core_strides(
	std::size_t input
) const noexcept
{
	return make_span(m_input_core_strides[input]);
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

bool slice_matching_layout_plan::reduces_images() const noexcept
{
	return m_reduces_images;
}

std::size_t slice_matching_layout_plan::get_output_operand(
	std::size_t output
) const noexcept
{
	return get_input_count() + output;
}

std::size_t slice_matching_layout_plan::get_element_operand() const noexcept
{
	return get_input_count() + get_output_count();
}

std::size_t slice_matching_layout_plan::get_index_operand(
	std::size_t input
) const noexcept
{
	return get_input_count() + get_output_count() + 1 + input;
}

} // namespace rexlib
