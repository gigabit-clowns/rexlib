// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core_map_launcher.hpp"
#include "core_map_plan.hpp"

#include "../../hardware/stream_program.hpp"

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
 * @brief Computes every position of the core of its outputs, at every
 * batch element, from a map built once per batch element from its inputs.
 *
 * One launch walks the innermost batch axes, and the host walks the
 * others, one launch per position. It needs no scratch. Without a batch
 * element or a position it launches nothing. It holds the device tables
 * its kernel reads, and records each launch's use of them.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
class core_map_program final
	: public stream_program
{
public:
	using launcher_type = bound_core_map_launcher<Outputs, Inputs>;

	/**
	 * @brief Construct a program.
	 *
	 * @param plan The plan.
	 * @param launcher The launcher of the kernel, for the element types of
	 * the operands, carrying what its kernel takes of the operation. Not
	 * empty.
	 * @param tables The tables its kernel reads, on the device of the queue
	 * the program is submitted to.
	 */
	core_map_program(
		core_map_plan plan,
		launcher_type launcher,
		std::vector<std::shared_ptr<const device_table>> tables
	);

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	core_map_plan m_plan;
	launcher_type m_launcher;
	std::vector<std::shared_ptr<const device_table>> m_tables;
	std::array<device_core, Outputs> m_output_cores;
	std::array<device_core, Inputs> m_input_cores;
};

} // namespace cuda
} // namespace rexlib

#include "core_map_program.inl"
