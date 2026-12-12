// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "top_selection_launcher.hpp"
#include "top_selection_plan.hpp"

#include "../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Writes, of each line of its input along an axis, the elements an
 * order puts first, each before the next, and their positions along the
 * line.
 *
 * Runs the launches of its plan for each launch of the lines, one after the
 * other in stream order: the passes of a selection by threads or by blocks,
 * or, group by group, those of a selection by sorting. Asks for device
 * scratch for the runs the passes keep, or for the entries a sort stages
 * and its temporary storage.
 */
class top_selection_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan of the selection.
	 * @param launcher The launchers, for the element type of the source,
	 * with launch functions.
	 *
	 * @throws error If the plan sorts and the sort cannot be sized.
	 */
	top_selection_program(
		top_selection_plan plan,
		const top_selection_launcher &launcher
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
	top_selection_plan m_plan;
	top_selection_launcher m_launcher;
	std::size_t m_sort_storage_bytes;
	std::vector<program_scratch_requirement> m_scratch_requirements;

	/// The scratch operand of the values and of the positions of each pair
	/// of run arrays, or of the entries and the storage of a sort; the
	/// largest std::size_t where there is none.
	std::array<std::size_t, 4> m_scratch_operands;

	std::size_t add_scratch(std::size_t size, std::size_t alignment);
	top_selection_memory locate_memory(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands
	) const;
};

} // namespace cuda
} // namespace rexlib
