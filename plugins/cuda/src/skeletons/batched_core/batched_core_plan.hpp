// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../loops/device_core.hpp"
#include "../../loops/kernel_layout.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{

class batched_core_layout_plan;

namespace cuda
{

/**
 * @brief The layout a batched-core kernel walks, and the core of every
 * operand it steps through at each batch element.
 *
 * Made from core's @ref batched_core_layout_plan: its batch layout, in
 * bytes, over the outputs and the inputs, which places each operand at the
 * first element of its core; and the core of every output and every input,
 * its strides in bytes. An input that carries the core of the outputs has
 * the core axes of the frame as its core, broadcast or not.
 */
class batched_core_plan
{
public:
	/**
	 * @brief Make the plan.
	 *
	 * @param plan The plan of the iteration, made without an index.
	 * @param output_element_sizes The size in bytes of the elements of each
	 * output.
	 * @param input_element_sizes The size in bytes of the elements of each
	 * input.
	 * @throws std::invalid_argument If the core of an operand has more than
	 * @ref device_core::max_rank axes, or if the batch layout of the plan
	 * does not hold exactly the outputs and the inputs.
	 */
	batched_core_plan(
		const batched_core_layout_plan &plan,
		span<const std::size_t> output_element_sizes,
		span<const std::size_t> input_element_sizes
	);

	/**
	 * @brief Get the layout of the kernel.
	 *
	 * @return const kernel_layout& The batch layout of the outputs and the
	 * inputs, in that order.
	 */
	const kernel_layout& get_layout() const noexcept;

	/**
	 * @brief Get the core of an output.
	 *
	 * @param output The output.
	 * @return const device_core& The core, along the core axes of the frame.
	 */
	const device_core& get_output_core(std::size_t output) const noexcept;

	/**
	 * @brief Get the core of an input.
	 *
	 * @param input The input.
	 * @return const device_core& The core: along the core axes of the frame
	 * for an input that carries the core of the outputs, and its own core
	 * otherwise.
	 */
	const device_core& get_input_core(std::size_t input) const noexcept;

private:
	kernel_layout m_layout;
	std::vector<device_core> m_output_cores;
	std::vector<device_core> m_input_cores;
};

} // namespace cuda
} // namespace rexlib
