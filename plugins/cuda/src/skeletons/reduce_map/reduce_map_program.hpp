// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduce_map_launcher.hpp"
#include "reduce_map_plan.hpp"

#include "../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Reduces the elements of its inputs along some axes to the
 * statistics of every block, and then maps every element of its inputs
 * with the statistics of its block into its outputs.
 *
 * Runs the passes of the reduction and then the launches of the map, in
 * stream order, so the map reads statistics that are complete and an output
 * may be an input. Asks for one buffer of device scratch for the
 * statistics, and one more when the first pass of the reduction leaves
 * accumulators there. Without blocks it launches nothing.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
class reduce_map_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan of the reduce-map.
	 * @param launcher The launchers, for the element types of the operands,
	 * with launch functions.
	 */
	reduce_map_program(
		reduce_map_plan plan,
		reduce_map_launcher<Outputs, Inputs> launcher
	);

	span<const program_scratch_requirement>
	get_scratch_requirements() const override;

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	void map(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		const void *statistics,
		const launch_context &context
	) const;

	reduce_map_plan m_plan;
	reduce_map_launcher<Outputs, Inputs> m_launcher;
	std::vector<program_scratch_requirement> m_scratch_requirements;
};

} // namespace cuda
} // namespace rexlib

#include "reduce_map_program.inl"
