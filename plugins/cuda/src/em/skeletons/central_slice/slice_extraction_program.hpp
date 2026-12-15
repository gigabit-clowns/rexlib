// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../../hardware/stream_program.hpp"
#include "../../../loops/device_core.hpp"
#include "../../../loops/kernel_layout.hpp"
#include "../../../skeletons/core_map/core_map_launcher.hpp"
#include "../../../skeletons/core_map/core_map_plan.hpp"

#include <rexlib/core/dispatch/operand_descriptor.hpp>

#include <array>
#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

class device_table;
class prepared_volumes;

/**
 * @brief Extracts slices on a device, in two stages: the volumes are
 * written into their prepared form, then a core map over the slices reads
 * them.
 *
 * Preparing knows nothing of the slices, and extracting nothing of the
 * volume operand's layout: the core map walks the batch with the volume
 * replaced by the table of the textures of the prepared volumes, one per
 * position the volume takes in the batch. The first stage is skipped while
 * the prepared volumes hold the volume operand of the launch, as its
 * content stamp says.
 */
class slice_extraction_program final
	: public stream_program
{
public:
	/// The kernels of the core map.
	using launcher_type = bound_core_map_launcher<1, 3>;

	/**
	 * @brief Construct the program of a plan.
	 *
	 * @param plan The core map over the slices, with the volume, the
	 * transform and the radial weights as its inputs.
	 * @param launcher The kernels of the core map.
	 * @param tables The device tables the core map reads.
	 * @param volumes The prepared volumes of the device.
	 * @param phases For an odd volume extent, the phases the preparation
	 * reads; null otherwise.
	 * @param volume The volume operand as the program was built for it,
	 * with no stamp.
	 */
	slice_extraction_program(
		core_map_plan plan,
		launcher_type launcher,
		std::vector<std::shared_ptr<const device_table>> tables,
		std::shared_ptr<prepared_volumes> volumes,
		std::shared_ptr<const device_table> phases,
		operand_descriptor volume
	);

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	core_map_plan m_plan;
	kernel_layout m_packed_layout;
	launcher_type m_launcher;
	std::vector<std::shared_ptr<const device_table>> m_tables;
	std::shared_ptr<prepared_volumes> m_volumes;
	std::shared_ptr<const device_table> m_phases;
	operand_descriptor m_volume;
	std::array<device_core, 1> m_output_cores;
	std::array<device_core, 3> m_input_cores;
};

} // namespace cuda
} // namespace rexlib
