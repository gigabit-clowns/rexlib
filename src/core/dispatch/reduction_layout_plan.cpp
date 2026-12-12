// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/reduction_layout_plan.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/layout/axis_operands.hpp>
#include <rexlib/core/layout/broadcast.hpp>
#include <rexlib/core/layout/counter_layout.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <sstream>
#include <stdexcept>

namespace rexlib
{

namespace
{

/**
 * @brief The space the inputs share.
 *
 * Broadcasting the inputs together before reducing is what lets one reduction
 * take an operand alongside the one being folded, such as a second vector.
 */
std::vector<std::size_t> broadcast_input_extents(
	span<const strided_layout> input_layouts
)
{
	std::vector<std::size_t> extents;
	input_layouts[0].get_extents(extents);

	std::vector<std::size_t> other;
	for (std::size_t i = 1; i < input_layouts.size(); ++i)
	{
		input_layouts[i].get_extents(other);
		broadcast_extents_accumulate(extents, make_span(other));
	}

	return extents;
}

/**
 * @brief The strides of an output along the axes that survive.
 *
 * With the reduced axes kept, the output has the rank of the space and the
 * surviving axes sit where they always were. With them dropped, the output
 * only has the surviving axes, in the same ascending order.
 */
std::vector<std::ptrdiff_t> map_output_strides(
	const strided_layout &layout,
	const std::vector<std::size_t> &kept_axes,
	std::size_t rank,
	bool keep_dimensions
)
{
	const auto expected_rank = keep_dimensions ? rank : kept_axes.size();
	if (layout.get_rank() != expected_rank)
	{
		std::ostringstream oss;
		oss << "reduction_layout_plan: An output of rank " << expected_rank
			<< " was expected, but one of rank " << layout.get_rank()
			<< " was given.";
		throw std::invalid_argument(oss.str());
	}

	std::vector<std::ptrdiff_t> strides;
	layout.get_strides(strides);

	std::vector<std::ptrdiff_t> result;
	result.reserve(kept_axes.size());
	for (std::size_t i = 0; i < kept_axes.size(); ++i)
	{
		result.push_back(strides[keep_dimensions ? kept_axes[i] : i]);
	}

	return result;
}

/**
 * @brief Check that a counter counts reduced axes only.
 *
 * Their order and repetitions are checked by @ref make_counter_layout.
 */
void check_counted_axes(
	const std::vector<std::size_t> &counted_axes,
	const std::vector<bool> &is_reduced
)
{
	for (const auto axis : counted_axes)
	{
		if (axis >= is_reduced.size() || !is_reduced[axis])
		{
			std::ostringstream oss;
			oss << "reduction_layout_plan: A counter counts axis " << axis
				<< ", which is not reduced.";
			throw std::invalid_argument(oss.str());
		}
	}
}

/**
 * @brief The layouts of some operands.
 */
std::vector<strided_layout> collect_layouts(
	span<const operand_descriptor> descriptors
)
{
	std::vector<strided_layout> layouts;
	layouts.reserve(descriptors.size());
	for (const auto &descriptor : descriptors)
	{
		layouts.push_back(descriptor.get_layout());
	}
	return layouts;
}

} // anonymous namespace

reduction_layout_plan::reduction_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> axes,
	bool keep_dimensions,
	span<const std::vector<std::size_t>> counters
)
	: reduction_layout_plan(
		make_span(collect_layouts(output_descriptors)),
		make_span(collect_layouts(input_descriptors)),
		axes,
		keep_dimensions,
		counters
	)
{
}

reduction_layout_plan::reduction_layout_plan(
	span<const strided_layout> output_layouts,
	span<const strided_layout> input_layouts,
	span<const std::size_t> axes,
	bool keep_dimensions,
	span<const std::vector<std::size_t>> counters
)
	: m_reduction_count(0)
{
	if (input_layouts.empty())
	{
		throw std::invalid_argument(
			"reduction_layout_plan: A reduction needs an input to fold."
		);
	}

	const auto extents = broadcast_input_extents(input_layouts);
	const auto rank = extents.size();

	std::vector<bool> is_reduced(rank, false);
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			std::ostringstream oss;
			oss << "reduction_layout_plan: Axis " << axis
				<< " is out of range for a rank of " << rank << ".";
			throw std::out_of_range(oss.str());
		}
		is_reduced[axis] = true;
	}

	std::vector<std::size_t> kept_axes;
	std::vector<std::size_t> reduced_axes;
	for (std::size_t i = 0; i < rank; ++i)
	{
		if (is_reduced[i])
		{
			reduced_axes.push_back(i);
		}
		else
		{
			kept_axes.push_back(i);
		}
	}

	const auto kept_extents =
		select_axes(make_span(extents), make_span(kept_axes));
	const auto reduced_extents =
		select_axes(make_span(extents), make_span(reduced_axes));

	joint_layout_builder kept_builder;
	joint_layout_builder reduced_builder;
	kept_builder.set_extents(make_span(kept_extents));
	reduced_builder.set_extents(make_span(reduced_extents));

	// The inputs come first so that they, and not the outputs, decide the
	// axis ordering: a reduction walks its inputs once per folded element for
	// every single output write.
	for (const auto &input_layout : input_layouts)
	{
		const auto layout = input_layout.broadcast_to(make_span(extents));
		add_operand_along(kept_builder, layout, make_span(kept_axes));

		// The offset belongs to the kept layout alone. The reduced cursor
		// displaces the pointer the kept one has already placed.
		add_displacement_along(
			reduced_builder,
			layout,
			make_span(reduced_axes)
		);
	}

	for (const auto &counted_axes : counters)
	{
		check_counted_axes(counted_axes, is_reduced);
		const auto counter = make_counter_layout(
			make_span(extents),
			make_span(counted_axes)
		);
		add_displacement_along(
			reduced_builder,
			counter,
			make_span(reduced_axes)
		);
	}

	for (const auto &layout : output_layouts)
	{
		const auto output_strides = map_output_strides(
			layout,
			kept_axes,
			rank,
			keep_dimensions
		);

		kept_builder.add_operand(
			make_span(kept_extents),
			make_span(output_strides),
			layout.get_offset()
		);
	}

	m_kept_layout = kept_builder.build();
	m_reduced_layout = reduced_builder.build();
	m_reduction_count = m_reduced_layout.compute_element_count();
}

const joint_layout& reduction_layout_plan::get_kept_layout() const noexcept
{
	return m_kept_layout;
}

const joint_layout&
reduction_layout_plan::get_reduced_layout() const noexcept
{
	return m_reduced_layout;
}

std::size_t reduction_layout_plan::get_reduction_count() const noexcept
{
	return m_reduction_count;
}

} // namespace rexlib
