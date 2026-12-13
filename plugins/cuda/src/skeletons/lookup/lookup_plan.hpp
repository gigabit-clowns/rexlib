// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/device_core.hpp"
#include "../../loops/kernel_layout.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class lookup_layout_plan;

namespace cuda
{

/**
 * @brief The layout a lookup kernel walks, and the core of each input it
 * looks up.
 *
 * Made from core's @ref lookup_layout_plan: its layout, in bytes, over the
 * outputs, the inputs and the counters the plan was asked for, the
 * elements of a counter one byte apart so that its offset is the index;
 * and the core of every input, its strides in bytes.
 */
class lookup_plan
{
public:
	/**
	 * @brief Make the plan.
	 *
	 * @param plan The plan of the iteration.
	 * @param output_element_sizes The size in bytes of the elements of each
	 * output.
	 * @param input_element_sizes The size in bytes of the elements of each
	 * input.
	 * @throws std::invalid_argument If the core of an input has more than
	 * @ref device_core::max_rank axes, or if the plan has fewer operands
	 * than the outputs and the inputs.
	 */
	lookup_plan(
		const lookup_layout_plan &plan,
		span<const std::size_t> output_element_sizes,
		span<const std::size_t> input_element_sizes
	);

	/**
	 * @brief Get the layout of the kernel.
	 *
	 * @return const kernel_layout& The layout of the outputs, the inputs and
	 * the counters, in that order.
	 */
	const kernel_layout& get_layout() const noexcept;

	/**
	 * @brief Get the core of an input.
	 *
	 * @param input The input.
	 * @return const device_core& The core, without axes for an input that
	 * carries the core of the outputs.
	 */
	const device_core& get_core(std::size_t input) const noexcept;

private:
	kernel_layout m_layout;
	std::vector<device_core> m_cores;
};

} // namespace cuda
} // namespace rexlib
