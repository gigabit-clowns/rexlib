// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "scan_launcher.hpp"
#include "scan_plan.hpp"

#include "../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Writes, for each element of its input along an axis, the merge of
 * the elements up to it.
 *
 * Runs the passes of its plan for each launch of the lines, one after the
 * other in stream order: the reduction of the chunks when the lines are
 * cut into them, then the scan passes. Asks for one buffer of device
 * scratch when the passes keep the accumulators of the chunks there.
 */
class scan_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan of the scan.
	 * @param launcher The launchers, for the element types of the operands,
	 * with launch functions.
	 */
	scan_program(scan_plan plan, const scan_launcher &launcher);

	span<const program_scratch_requirement>
	get_scratch_requirements() const override;

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	scan_plan m_plan;
	scan_launcher m_launcher;
	std::vector<program_scratch_requirement> m_scratch_requirements;
};

} // namespace cuda
} // namespace rexlib
