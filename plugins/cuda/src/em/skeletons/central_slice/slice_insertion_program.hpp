// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_insertion_launchers.hpp"

#include "../../../hardware/stream_program.hpp"

#include <rexlib/core/hardware/program_scratch_requirement.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

class device_table;

/**
 * @brief Inserts slices on a device, in runs, each a prepare and a gather.
 *
 * A run takes the same slices of every accumulator pair, as many as the
 * scratch budget holds. The prepare stage sums each slice over its images
 * and shifts into the scratch; the gather gives each voxel of the stored
 * half of an accumulator to one thread, which adds the run's slices at the
 * voxel, in their order, to the voxel's value. So two launches give the
 * same bits, and so does a batch cut along its slice or accumulator axes
 * into calls made in order. A cut along the images or the shifts does not:
 * they are summed first.
 */
class slice_insertion_program final
	: public stream_program
{
public:
	/**
	 * @brief Construct the program.
	 *
	 * @param operands What the stages read of the operands, but for the
	 * pointers, which a launch fills in.
	 * @param window The window.
	 * @param parameters The parameters of the sample weight, as its bytes.
	 * @param prepare The prepare stage.
	 * @param gather The gather.
	 * @param tables The tables the stages read: the offsets first.
	 * @param kept_count The accumulator pairs.
	 * @param run_size The slices of a run.
	 * @param real_size The size of the real type.
	 * @param geometry_size The size of a slice's geometry.
	 */
	slice_insertion_program(
		const slice_insertion_operands &operands,
		const slice_insertion_window &window,
		std::vector<unsigned char> parameters,
		slice_insertion_prepare_launcher prepare,
		slice_insertion_gather_launcher gather,
		std::vector<std::shared_ptr<const device_table>> tables,
		std::int64_t kept_count,
		std::int64_t run_size,
		std::size_t real_size,
		std::size_t geometry_size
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
	slice_insertion_operands m_operands;
	slice_insertion_window m_window;
	std::vector<unsigned char> m_parameters;
	slice_insertion_prepare_launcher m_prepare;
	slice_insertion_gather_launcher m_gather;
	std::vector<std::shared_ptr<const device_table>> m_tables;
	std::int64_t m_kept_count;
	std::int64_t m_run_size;
	std::vector<program_scratch_requirement> m_scratch_requirements;
};

} // namespace cuda
} // namespace rexlib
