// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "prepared_volumes.hpp"
#include "slice_matching_launchers.hpp"
#include "slice_matching_layout.hpp"
#include "slice_window_arguments.hpp"

#include "../../../hardware/stream_program.hpp"
#include "../../../loops/device_core.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

class device_table;

/**
 * @brief The launchers of the stages of a matching.
 */
struct slice_matching_program_launchers
{
	/// The stages of the real type.
	const slice_matching_stages *stages;
	/// The stages of the statistic for the real type.
	const slice_matching_statistic_stages *statistic;
	/// The extraction of the window.
	slice_matching_extract_launcher extract;
	/// The row side, which holds the transfer.
	slice_matching_rows_launcher rows;
};

/**
 * @brief The tables a matching reads on its device.
 *
 * A matching that issues no run has only the first.
 */
struct slice_matching_tables
{
	/// The offsets of every group. See slice_matching_layout.
	std::shared_ptr<const device_table> offsets;
	/// The offset of each element of the radial weights, in bytes.
	std::shared_ptr<const device_table> radial_offsets;
	/// The samples of a slice, padded to whole strides.
	std::shared_ptr<const device_table> samples;
	/// Per shell, the samples up to it.
	std::shared_ptr<const device_table> shell_ends;
	/// The table of a Kaiser-Bessel window, or null.
	std::shared_ptr<const device_table> window;
	/// What the fill of a volume of odd extent reads, or null.
	std::shared_ptr<const device_table> volume_phases;
};

/**
 * @brief The volumes a matching reads its slices from.
 */
struct slice_matching_volumes
{
	/// The prepared volumes of the device.
	std::shared_ptr<prepared_volumes> prepared;
	/// The operand of the volumes, where each starts, their extent and
	/// their type.
	prepared_volumes_source source;
	/// A volume.
	device_core core;
};

/**
 * @brief A run of a matching as its program issues it.
 */
struct slice_matching_program_run
{
	/// The ranges of the run. Its scratch is set at each launch.
	slice_matching_device_run ranges;
	/// Whether it is the first run of its range of slices, which extracts
	/// them.
	bool extracts;
};

/**
 * @brief The program of a slice matching: for every hypothesis, an image
 * with an orientation and a shift, what the match of the image with the
 * slice of the orientation adds to its outputs, as its statistic says.
 *
 * It issues its stages on the stream of the launch, run after run, and
 * waits for none. The slices of a run are extracted once from the
 * prepared volumes, which the device keeps from a launch to the next.
 *
 * @see slice_matching_layout
 * @see slice_matching_stages
 */
class slice_matching_program final
	: public stream_program
{
public:
	/**
	 * @brief Constructor.
	 *
	 * @param operands The operands, but for their pointers and their
	 * tables.
	 * @param inputs Which input of the matching is which.
	 * @param runs The runs, in the order they are issued. Without runs
	 * the program gives each output its accumulator, if @p operands
	 * accumulates, and does nothing otherwise.
	 * @param scratch The scratch of the largest run and of the launch.
	 * @param launchers The launchers of the stages.
	 * @param window The window the slices are extracted with.
	 * @param parameters What the host derived from the operation for the
	 * transfer.
	 * @param tables The tables.
	 * @param volumes The volumes.
	 */
	slice_matching_program(
		const slice_matching_operands &operands,
		const slice_matching_inputs &inputs,
		std::vector<slice_matching_program_run> runs,
		const slice_matching_scratch_sizes &scratch,
		const slice_matching_program_launchers &launchers,
		const slice_window_arguments &window,
		std::vector<unsigned char> parameters,
		slice_matching_tables tables,
		slice_matching_volumes volumes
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
	/// The arrays of the scratch.
	static constexpr std::size_t scratch_array_count = 21;

	slice_matching_operands m_operands;
	slice_matching_inputs m_inputs;
	std::vector<slice_matching_program_run> m_runs;
	slice_matching_program_launchers m_launchers;
	slice_window_arguments m_window;
	std::vector<unsigned char> m_parameters;
	slice_matching_tables m_tables;
	slice_matching_volumes m_volumes;
	/// Where each array starts in the scratch.
	std::array<std::size_t, scratch_array_count> m_scratch_offsets;
	/// The bytes of the sums kept across runs.
	std::size_t m_sums_size;
	std::vector<program_scratch_requirement> m_scratch_requirements;

	/// The tables the program holds.
	std::array<const device_table*, 6> list_tables() const noexcept;

	/// Give a run its arrays of a scratch.
	slice_matching_device_run place(
		const slice_matching_device_run &ranges,
		char *scratch
	) const noexcept;

	/// Issue the stages of every run.
	void issue(
		const slice_matching_operands &operands,
		char *scratch,
		const launch_context &context
	) const;
};

} // namespace cuda
} // namespace rexlib
