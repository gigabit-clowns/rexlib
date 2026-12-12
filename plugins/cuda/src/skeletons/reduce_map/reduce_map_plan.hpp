// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../reduction/reduction_plan.hpp"

#include "../../loops/kernel_layout.hpp"

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{

class reduce_map_layout_plan;

namespace cuda
{

/**
 * @brief The launches of a reduce-map: the passes of the reduction into
 * the statistics of every block, and the layout of the map.
 *
 * The reduction is planned as any other (@ref reduction_plan), with the
 * statistics as its output, contiguous in row major order over the axes
 * that are not reduced. The map is split for the kernels as an
 * elementwise layout (@ref kernel_layout) of the outputs, the inputs and
 * the statistics.
 */
class reduce_map_plan
{
public:
	/**
	 * @brief Plan the launches of a reduce-map.
	 *
	 * @param layouts The layouts of the reduction and of the map.
	 * @param output_element_sizes The size in bytes of the elements of each
	 * output.
	 * @param input_element_sizes The size in bytes of the elements of each
	 * input.
	 * @param statistics_size The size in bytes of the statistics of a
	 * block.
	 *
	 * @throws std::invalid_argument If the layouts do not have an operand
	 * for each output, input and the statistics.
	 */
	reduce_map_plan(
		const reduce_map_layout_plan &layouts,
		span<const std::size_t> output_element_sizes,
		span<const std::size_t> input_element_sizes,
		std::size_t statistics_size
	);

	/**
	 * @brief Get the plan of the reduction.
	 *
	 * @return const reduction_plan& The passes into the statistics.
	 */
	const reduction_plan& get_reduction_plan() const noexcept;

	/**
	 * @brief Get the layout of the map.
	 *
	 * @return const kernel_layout& The outputs, the inputs and then the
	 * statistics.
	 */
	const kernel_layout& get_map_layout() const noexcept;

	/**
	 * @brief Get the number of blocks.
	 *
	 * @return std::uint64_t The number of statistics the reduction leaves.
	 */
	std::uint64_t get_block_count() const noexcept;

private:
	reduction_plan m_reduction_plan;
	kernel_layout m_map_layout;
	std::uint64_t m_block_count;
};

} // namespace cuda
} // namespace rexlib
