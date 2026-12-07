// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <backends/cpu/loops/layouts/axis_operands.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace rexlib
{
namespace cpu
{

namespace
{

std::size_t compute_product(const std::vector<std::size_t> &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief The axes with a smaller stride than the scan axis, in ascending
 * order.
 */
std::vector<std::size_t> find_local_axes(
	const std::vector<std::ptrdiff_t> &strides,
	std::size_t axis
)
{
	std::vector<std::size_t> result;
	for (std::size_t i = 0; i < strides.size(); ++i)
	{
		if (std::abs(strides[i]) < std::abs(strides[axis]))
		{
			result.push_back(i);
		}
	}
	return result;
}

/**
 * @brief The axes that are neither the scan axis nor a slab axis, in
 * ascending order.
 */
std::vector<std::size_t> find_batch_axes(
	const std::vector<std::size_t> &slab_axes,
	std::size_t axis,
	std::size_t rank
)
{
	std::vector<bool> is_batch(rank, true);
	is_batch[axis] = false;
	for (const auto slab_axis : slab_axes)
	{
		is_batch[slab_axis] = false;
	}

	std::vector<std::size_t> result;
	for (std::size_t i = 0; i < rank; ++i)
	{
		if (is_batch[i])
		{
			result.push_back(i);
		}
	}
	return result;
}

/**
 * @brief Broadcast an operand to the extents of a scan along every axis
 * but the scan axis, along which it keeps its own extent.
 */
strided_layout broadcast_beside_axis(
	const strided_layout &layout,
	std::vector<std::size_t> extents,
	std::size_t axis
)
{
	const auto rank = extents.size();
	const auto operand_rank = layout.get_rank();
	if (operand_rank > rank || operand_rank + axis < rank)
	{
		std::ostringstream oss;
		oss << "scan_layout_plan: An operand of rank " << operand_rank
			<< " does not have axis " << axis << " of a scan of rank "
			<< rank << ".";
		throw std::invalid_argument(oss.str());
	}

	std::vector<std::size_t> operand_extents;
	layout.get_extents(operand_extents);
	extents[axis] = operand_extents[axis - (rank - operand_rank)];
	return layout.broadcast_to(make_span(extents));
}

/**
 * @brief The first operand among those with the largest extent along the
 * scan axis.
 */
std::size_t find_longest_operand(
	const std::vector<std::size_t> &axis_extents
) noexcept
{
	const auto longest =
		std::max_element(axis_extents.begin(), axis_extents.end());
	return static_cast<std::size_t>(
		std::distance(axis_extents.begin(), longest)
	);
}

} // anonymous namespace

scan_layout_plan::scan_layout_plan(
	span<const operand_descriptor> output_descriptors,
	span<const operand_descriptor> input_descriptors,
	std::size_t axis,
	std::size_t minimum_slab_count
)
	: m_slab_count(0)
{
	if (output_descriptors.empty())
	{
		throw std::invalid_argument(
			"scan_layout_plan: A scan needs at least one output."
		);
	}

	std::vector<std::size_t> extents;
	output_descriptors[0].get_layout().get_extents(extents);
	const auto rank = extents.size();
	if (axis >= rank)
	{
		std::ostringstream oss;
		oss << "scan_layout_plan: Axis " << axis
			<< " is out of range for a rank of " << rank << ".";
		throw std::out_of_range(oss.str());
	}

	std::vector<strided_layout> layouts;
	for (const auto &descriptor : output_descriptors)
	{
		layouts.push_back(
			broadcast_beside_axis(descriptor.get_layout(), extents, axis)
		);
	}
	for (const auto &descriptor : input_descriptors)
	{
		layouts.push_back(
			broadcast_beside_axis(descriptor.get_layout(), extents, axis)
		);
	}

	std::vector<std::size_t> operand_extents;
	std::vector<std::ptrdiff_t> operand_strides;
	for (const auto &layout : layouts)
	{
		layout.get_extents(operand_extents);
		layout.get_strides(operand_strides);
		m_axis_extents.push_back(operand_extents[axis]);
		m_axis_strides.push_back(operand_strides[axis]);
	}
	layouts[find_longest_operand(m_axis_extents)].get_strides(operand_strides);

	auto slab_axes = find_local_axes(operand_strides, axis);
	auto slab_extents = select_axes(make_span(extents), make_span(slab_axes));
	if (compute_product(slab_extents) < minimum_slab_count)
	{
		slab_axes.clear();
		slab_extents.clear();
	}
	const auto batch_axes = find_batch_axes(slab_axes, axis, rank);
	const auto batch_extents =
		select_axes(make_span(extents), make_span(batch_axes));

	joint_layout_builder batch_builder;
	batch_builder.set_extents(make_span(batch_extents));
	joint_layout_builder slab_builder;
	slab_builder.set_extents(make_span(slab_extents));
	for (const auto &layout : layouts)
	{
		add_operand_along(batch_builder, layout, make_span(batch_axes));
		add_displacement_along(slab_builder, layout, make_span(slab_axes));
	}

	m_batch_layout = batch_builder.build();
	m_slab_layout = slab_builder.build();
	m_slab_count = compute_product(slab_extents);
}

const joint_layout& scan_layout_plan::get_batch_layout() const noexcept
{
	return m_batch_layout;
}

const joint_layout& scan_layout_plan::get_slab_layout() const noexcept
{
	return m_slab_layout;
}

std::size_t scan_layout_plan::get_slab_count() const noexcept
{
	return m_slab_count;
}

std::size_t
scan_layout_plan::get_axis_extent(std::size_t operand) const noexcept
{
	return m_axis_extents[operand];
}

std::ptrdiff_t
scan_layout_plan::get_axis_stride(std::size_t operand) const noexcept
{
	return m_axis_strides[operand];
}

} // namespace cpu
} // namespace rexlib
