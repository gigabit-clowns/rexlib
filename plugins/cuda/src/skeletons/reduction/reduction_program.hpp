// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_launcher.hpp"
#include "reduction_plan.hpp"

#include "../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Folds the elements of its inputs along some axes into one element
 * of its output for each position of the others.
 *
 * Runs the passes of its plan for each launch of the kept layout, one
 * after the other, so the scratch of one is free for the next. Asks for
 * one buffer of device scratch when the first pass leaves accumulators
 * there.
 *
 * @tparam Inputs Number of inputs.
 * @tparam Counters Number of counters of the reduced layout, after the
 * inputs.
 */
template <std::size_t Inputs, std::size_t Counters = 0>
class reduction_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan of the reduction.
	 * @param launcher The launcher, for the element types of the operands,
	 * with a launch function.
	 */
	reduction_program(
		reduction_plan plan,
		reduction_launcher<Inputs, Counters> launcher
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
	reduction_plan m_plan;
	reduction_launcher<Inputs, Counters> m_launcher;
	std::vector<program_scratch_requirement> m_scratch_requirements;
};

} // namespace cuda
} // namespace rexlib

#include "reduction_program.inl"
