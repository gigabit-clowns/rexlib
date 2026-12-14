// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "core_map_launcher.hpp"
#include "core_map_plan.hpp"

#include "../../hardware/stream_program.hpp"

#include <array>
#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Computes every position of the core of its outputs, at every
 * batch element, from a map built once per batch element from its inputs.
 *
 * One launch walks the innermost batch axes, and the host walks the
 * others, one launch per position. It needs no scratch. Without a batch
 * element or a position it launches nothing.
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
	 */
	core_map_program(core_map_plan plan, launcher_type launcher);

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	core_map_plan m_plan;
	launcher_type m_launcher;
	std::array<device_core, Outputs> m_output_cores;
	std::array<device_core, Inputs> m_input_cores;
};

} // namespace cuda
} // namespace rexlib

#include "core_map_program.inl"
