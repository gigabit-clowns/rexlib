// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/reduce_map_layout_plan.hpp>

#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <array>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace rexlib
{

namespace
{

/**
 * @brief The extents of the first output, which are the iteration space.
 */
std::vector<std::size_t> get_space_extents(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors
)
{
	if (output_descriptors.empty() || input_descriptors.empty())
	{
		throw std::invalid_argument(
			"reduce_map_layout_plan: At least one output operand and one "
			"input operand are needed."
		);
	}

	std::vector<std::size_t> extents;
	output_descriptors[0].get_layout().get_extents(extents);
	return extents;
}

/**
 * @brief Whether each axis of a rank is reduced.
 */
std::vector<bool> mark_reduced_axes(
	span<const std::size_t> axes,
	std::size_t rank
)
{
	std::vector<bool> is_reduced(rank, false);
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			std::ostringstream oss;
			oss << "reduce_map_layout_plan: Axis " << axis
				<< " is out of range for a rank of " << rank << ".";
			throw std::out_of_range(oss.str());
		}
		is_reduced[axis] = true;
	}
	return is_reduced;
}

/**
 * @brief The layouts of the inputs, broadcast to the iteration space.
 */
std::vector<strided_layout> broadcast_inputs(
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> extents
)
{
	std::vector<strided_layout> layouts;
	layouts.reserve(input_descriptors.size());
	for (const auto &descriptor : input_descriptors)
	{
		layouts.push_back(descriptor.get_layout().broadcast_to(extents));
	}
	return layouts;
}

/**
 * @brief The statistics: contiguous, in row major order, over the extents
 * that are not reduced.
 */
strided_layout make_statistics_layout(
	span<const std::size_t> extents,
	const std::vector<bool> &is_reduced
)
{
	std::vector<std::size_t> kept_extents;
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		if (!is_reduced[i])
		{
			kept_extents.push_back(extents[i]);
		}
	}
	return strided_layout::make_contiguous_layout(make_span(kept_extents));
}

/**
 * @brief The statistics over the whole iteration space: they do not
 * advance along the reduced axes.
 */
std::vector<std::ptrdiff_t> spread_statistics_strides(
	const strided_layout &statistics,
	const std::vector<bool> &is_reduced
)
{
	std::vector<std::ptrdiff_t> kept_strides;
	statistics.get_strides(kept_strides);

	std::vector<std::ptrdiff_t> strides(is_reduced.size(), 0);
	std::size_t kept = 0;
	for (std::size_t i = 0; i < is_reduced.size(); ++i)
	{
		if (!is_reduced[i])
		{
			strides[i] = kept_strides[kept++];
		}
	}
	return strides;
}

/**
 * @brief The layouts of the reduction: the inputs, broadcast to the
 * iteration space, folded into the statistics.
 */
reduction_layout_plan make_reduction_layouts(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> axes
)
{
	const auto extents =
		get_space_extents(output_descriptors, input_descriptors);
	const auto is_reduced = mark_reduced_axes(axes, extents.size());
	const auto inputs = broadcast_inputs(input_descriptors, make_span(extents));
	const std::array<strided_layout, 1> statistics = {{
		make_statistics_layout(make_span(extents), is_reduced)
	}};
	return reduction_layout_plan(
		make_span(statistics),
		make_span(inputs),
		axes,
		false
	);
}

/**
 * @brief The layout of the map: the outputs, the inputs and the
 * statistics.
 */
joint_layout make_map_layout(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> axes
)
{
	const auto extents =
		get_space_extents(output_descriptors, input_descriptors);
	const auto is_reduced = mark_reduced_axes(axes, extents.size());
	const auto statistics_strides = spread_statistics_strides(
		make_statistics_layout(make_span(extents), is_reduced),
		is_reduced
	);

	joint_layout_builder builder;
	builder.set_extents(make_span(extents));
	for (const auto &descriptor : output_descriptors)
	{
		builder.add_operand(descriptor.get_layout());
	}
	for (const auto &input :
		broadcast_inputs(input_descriptors, make_span(extents)))
	{
		builder.add_operand(input);
	}
	builder.add_operand(
		make_span(extents),
		make_span(statistics_strides),
		0
	);
	return builder.build();
}

} // anonymous namespace

reduce_map_layout_plan::reduce_map_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> axes
)
	: m_reduction_layouts(
		make_reduction_layouts(output_descriptors, input_descriptors, axes)
	)
	, m_map_layout(
		make_map_layout(output_descriptors, input_descriptors, axes)
	)
	, m_block_count(
		m_reduction_layouts.get_kept_layout().compute_element_count()
	)
{
}

const reduction_layout_plan&
reduce_map_layout_plan::get_reduction_layouts() const noexcept
{
	return m_reduction_layouts;
}

const joint_layout& reduce_map_layout_plan::get_map_layout() const noexcept
{
	return m_map_layout;
}

std::size_t reduce_map_layout_plan::get_block_count() const noexcept
{
	return m_block_count;
}

} // namespace rexlib
