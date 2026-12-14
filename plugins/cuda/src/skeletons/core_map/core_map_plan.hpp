// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../batched_core/batched_core_plan.hpp"

#include "../../loops/core_map_schedule.hpp"
#include "../../loops/core_walk.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class batched_core_layout_plan;

namespace cuda
{

/**
 * @brief What a core map walks: the batch elements and the cores of a
 * batched-core plan, the walk of the core of the outputs, and how the
 * threads share them out.
 *
 * The walk follows the memory of the first output. The schedule's regime
 * is @ref core_map_regime::batch_inner when the first output steps between
 * its batch elements by fewer bytes than between the first two positions of
 * the walk.
 */
class core_map_plan
{
public:
	/**
	 * @brief Make the plan.
	 *
	 * @param plan The plan of the iteration, made without an index.
	 * @param output_element_sizes The size in bytes of the elements of each
	 * output, at least one.
	 * @param input_element_sizes The size in bytes of the elements of each
	 * input.
	 * @throws std::invalid_argument As @ref batched_core_plan does, or if
	 * the core of the outputs has 2^32 positions or more.
	 */
	core_map_plan(
		const batched_core_layout_plan &plan,
		span<const std::size_t> output_element_sizes,
		span<const std::size_t> input_element_sizes
	);

	/**
	 * @brief Get the batch elements and the cores.
	 *
	 * @return const batched_core_plan& The plan.
	 */
	const batched_core_plan& get_batched_core_plan() const noexcept;

	/**
	 * @brief Get the walk of the core of the outputs.
	 *
	 * @return const core_walk& The walk.
	 */
	const core_walk& get_walk() const noexcept;

	/**
	 * @brief Get how the threads share out the positions.
	 *
	 * @return const core_map_schedule& The schedule.
	 */
	const core_map_schedule& get_schedule() const noexcept;

private:
	batched_core_plan m_plan;
	core_walk m_walk;
	core_map_schedule m_schedule;
};

/**
 * @brief Check whether a core map can walk the cores of a plan.
 *
 * @param plan The plan of the batch elements and the cores.
 * @param output_count The number of outputs.
 * @param input_count The number of inputs.
 * @return true Every core has at most @ref device_core::max_rank axes and
 * the core of the outputs fewer than 2^32 positions.
 * @return false Otherwise.
 */
bool can_walk_cores(
	const batched_core_layout_plan &plan,
	std::size_t output_count,
	std::size_t input_count
) noexcept;

} // namespace cuda
} // namespace rexlib
