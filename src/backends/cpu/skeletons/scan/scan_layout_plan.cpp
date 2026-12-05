// SPDX-License-Identifier: GPL-3.0-only

#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <backends/cpu/loops/layouts/axis_operands.hpp>

#include <core/layout/axis_values.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstdlib>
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

} // anonymous namespace

scan_layout_plan::scan_layout_plan(
	const operand_descriptor &output_descriptor,
	const operand_descriptor &input_descriptor,
	std::size_t axis,
	std::size_t minimum_slab_count
)
	: m_scan_count(0)
	, m_slab_count(0)
	, m_result_stride(0)
	, m_value_stride(0)
{
	const auto &result_layout = output_descriptor.get_layout();
	std::vector<std::size_t> extents;
	result_layout.get_extents(extents);
	const auto rank = extents.size();
	if (axis >= rank)
	{
		std::ostringstream oss;
		oss << "scan_layout_plan: Axis " << axis
			<< " is out of range for a rank of " << rank << ".";
		throw std::out_of_range(oss.str());
	}

	const auto value_layout =
		input_descriptor.get_layout().broadcast_to(make_span(extents));
	std::vector<std::ptrdiff_t> result_strides;
	std::vector<std::ptrdiff_t> value_strides;
	result_layout.get_strides(result_strides);
	value_layout.get_strides(value_strides);

	auto slab_axes = find_local_axes(result_strides, axis);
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
	add_operand_along(batch_builder, result_layout, make_span(batch_axes));
	add_operand_along(batch_builder, value_layout, make_span(batch_axes));

	joint_layout_builder seed_builder;
	seed_builder.set_extents(make_span(slab_extents));
	add_displacement_along(seed_builder, result_layout, make_span(slab_axes));
	add_displacement_along(seed_builder, value_layout, make_span(slab_axes));

	joint_layout_builder step_builder;
	step_builder.set_extents(make_span(slab_extents));
	add_displacement_along(step_builder, result_layout, make_span(slab_axes));
	add_displacement_along(step_builder, result_layout, make_span(slab_axes));
	add_displacement_along(step_builder, value_layout, make_span(slab_axes));

	m_batch_layout = batch_builder.build();
	m_seed_layout = seed_builder.build();
	m_step_layout = step_builder.build();
	m_scan_count = extents[axis];
	m_slab_count = compute_product(slab_extents);
	m_result_stride = result_strides[axis];
	m_value_stride = value_strides[axis];
}

const joint_layout& scan_layout_plan::get_batch_layout() const noexcept
{
	return m_batch_layout;
}

const joint_layout& scan_layout_plan::get_seed_layout() const noexcept
{
	return m_seed_layout;
}

const joint_layout& scan_layout_plan::get_step_layout() const noexcept
{
	return m_step_layout;
}

std::size_t scan_layout_plan::get_scan_count() const noexcept
{
	return m_scan_count;
}

std::size_t scan_layout_plan::get_slab_count() const noexcept
{
	return m_slab_count;
}

std::ptrdiff_t scan_layout_plan::get_result_stride() const noexcept
{
	return m_result_stride;
}

std::ptrdiff_t scan_layout_plan::get_value_stride() const noexcept
{
	return m_value_stride;
}

} // namespace cpu
} // namespace rexlib
