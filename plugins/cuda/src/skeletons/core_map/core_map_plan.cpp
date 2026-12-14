// SPDX-License-Identifier: GPL-3.0-only

#include "core_map_plan.hpp"

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/layout/joint_layout.hpp>

#include <cstdint>
#include <cstdlib>
#include <limits>

namespace rexlib
{
namespace cuda
{

namespace
{

/**
 * @brief Get how far apart, in bytes, the batch elements of the first
 * output closest to each other are, as a magnitude: zero without a batch
 * axis of more than one element.
 */
std::int64_t get_batch_stride(
	const batched_core_layout_plan &plan,
	std::size_t element_size
)
{
	const auto &layout = plan.get_batch_layout();
	const auto extents = layout.get_extents();
	const auto strides = layout.get_strides(0);
	std::int64_t closest = 0;
	for (std::size_t axis = 0; axis < extents.size(); ++axis)
	{
		const auto stride = std::llabs(strides[axis]) *
			static_cast<std::int64_t>(element_size);
		if (extents[axis] > 1 && stride != 0 &&
			(closest == 0 || stride < closest))
		{
			closest = stride;
		}
	}
	return closest;
}

/**
 * @brief Get how far apart, in bytes, the first two positions of a walk
 * are in a core, as a magnitude: zero for a walk without a step.
 */
std::int64_t get_core_stride(const core_walk &walk, const device_core &core)
{
	return walk.get_rank() == 0
		? 0
		: std::llabs(core.get_stride(walk.get_axis(0)));
}

} // anonymous namespace

core_map_plan::core_map_plan(
	const batched_core_layout_plan &plan,
	span<const std::size_t> output_element_sizes,
	span<const std::size_t> input_element_sizes
)
	: m_plan(plan, output_element_sizes, input_element_sizes)
	, m_walk(make_core_walk(m_plan.get_output_core(0)))
	, m_schedule(
		make_core_map_schedule(
			m_walk,
			get_core_stride(m_walk, m_plan.get_output_core(0)),
			get_batch_stride(plan, output_element_sizes[0])
		)
	)
{
}

const batched_core_plan& core_map_plan::get_batched_core_plan() const noexcept
{
	return m_plan;
}

const core_walk& core_map_plan::get_walk() const noexcept
{
	return m_walk;
}

const core_map_schedule& core_map_plan::get_schedule() const noexcept
{
	return m_schedule;
}

bool can_walk_cores(
	const batched_core_layout_plan &plan,
	std::size_t output_count,
	std::size_t input_count
) noexcept
{
	if (plan.get_core_count() > std::numeric_limits<std::uint32_t>::max())
	{
		return false;
	}
	for (std::size_t output = 0; output < output_count; ++output)
	{
		if (plan.get_output_core_strides(output).size() >
			device_core::max_rank)
		{
			return false;
		}
	}
	for (std::size_t input = 0; input < input_count; ++input)
	{
		if (plan.get_input_core_extents(input).size() >
			device_core::max_rank)
		{
			return false;
		}
	}
	return true;
}

} // namespace cuda
} // namespace rexlib
