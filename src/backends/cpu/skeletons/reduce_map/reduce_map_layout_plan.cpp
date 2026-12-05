// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/reduce_map/reduce_map_layout_plan.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <sstream>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief The axes of a rank that are not among the given ones, in
 * ascending order.
 */
std::vector<std::size_t> complement_axes(
	span<const std::size_t> axes,
	std::size_t rank
)
{
	std::vector<bool> is_named(rank, false);
	for (const auto axis : axes)
	{
		if (axis >= rank)
		{
			std::ostringstream oss;
			oss << "reduce_map_layout_plan: Axis " << axis
				<< " is out of range for a rank of " << rank << ".";
			throw std::out_of_range(oss.str());
		}
		is_named[axis] = true;
	}

	std::vector<std::size_t> result;
	for (std::size_t i = 0; i < rank; ++i)
	{
		if (!is_named[i])
		{
			result.push_back(i);
		}
	}
	return result;
}

} // anonymous namespace

reduce_map_layout_plan::reduce_map_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	span<const std::size_t> axes
)
	: m_reduction_count(0)
	, m_block_count(0)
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
	const auto rank = extents.size();

	const auto kept_axes = complement_axes(axes, rank);
	const auto reduced_axes = complement_axes(make_span(kept_axes), rank);
	const auto kept_extents =
		select_axes(make_span(extents), make_span(kept_axes));
	const auto reduced_extents =
		select_axes(make_span(extents), make_span(reduced_axes));

	joint_layout_builder kept_builder;
	joint_layout_builder reduced_builder;
	joint_layout_builder map_builder;
	kept_builder.set_extents(make_span(kept_extents));
	reduced_builder.set_extents(make_span(reduced_extents));
	map_builder.set_extents(make_span(extents));

	for (const auto &descriptor : output_descriptors)
	{
		map_builder.add_operand(descriptor.get_layout());
	}

	std::vector<std::ptrdiff_t> strides;
	for (const auto &descriptor : input_descriptors)
	{
		const auto layout =
			descriptor.get_layout().broadcast_to(make_span(extents));
		layout.get_strides(strides);

		const auto kept_strides =
			select_axes(make_span(strides), make_span(kept_axes));
		kept_builder.add_operand(
			make_span(kept_extents),
			make_span(kept_strides),
			layout.get_offset()
		);

		const auto reduced_strides =
			select_axes(make_span(strides), make_span(reduced_axes));
		reduced_builder.add_operand(
			make_span(reduced_extents),
			make_span(reduced_strides),
			0
		);

		map_builder.add_operand(layout);
	}

	const auto statistics_layout =
		strided_layout::make_contiguous_layout(make_span(kept_extents));
	statistics_layout.get_strides(strides);
	kept_builder.add_operand(
		make_span(kept_extents),
		make_span(strides),
		0
	);

	std::vector<std::ptrdiff_t> block_strides(rank, 0);
	for (std::size_t i = 0; i < kept_axes.size(); ++i)
	{
		block_strides[kept_axes[i]] = strides[i];
	}
	map_builder.add_operand(
		make_span(extents),
		make_span(block_strides),
		0
	);

	m_kept_layout = kept_builder.build();
	m_reduced_layout = reduced_builder.build();
	m_map_layout = map_builder.build();
	m_reduction_count = m_reduced_layout.compute_element_count();
	m_block_count = statistics_layout.compute_element_count();
}

const joint_layout&
reduce_map_layout_plan::get_kept_layout() const noexcept
{
	return m_kept_layout;
}

const joint_layout&
reduce_map_layout_plan::get_reduced_layout() const noexcept
{
	return m_reduced_layout;
}

const joint_layout&
reduce_map_layout_plan::get_map_layout() const noexcept
{
	return m_map_layout;
}

std::size_t reduce_map_layout_plan::get_reduction_count() const noexcept
{
	return m_reduction_count;
}

std::size_t reduce_map_layout_plan::get_block_count() const noexcept
{
	return m_block_count;
}

} // namespace cpu
} // namespace rexlib
