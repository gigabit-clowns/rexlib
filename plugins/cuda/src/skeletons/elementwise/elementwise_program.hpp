// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher.hpp"

#include "../../hardware/stream_program.hpp"
#include "../../loops/kernel_layout.hpp"

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Computes every element of its outputs from the elements of its
 * inputs at the same position.
 *
 * One launch walks the innermost axes of the layout, and the host walks the
 * others, one launch per position.
 *
 * @tparam Outputs Number of outputs.
 * @tparam Inputs Number of inputs.
 */
template <std::size_t Outputs, std::size_t Inputs>
class elementwise_program final
	: public stream_program
{
public:
	using launcher_type = elementwise_launcher<Outputs, Inputs>;

	/**
	 * @brief Construct a program.
	 *
	 * @param layout The layout of the operands, the outputs first.
	 * @param launcher The launcher of the kernel, for the element types of
	 * the operands. Not null.
	 */
	elementwise_program(kernel_layout layout, launcher_type launcher) noexcept;

	void launch(
		span<const std::shared_ptr<buffer>> output_operands,
		span<const std::shared_ptr<const buffer>> input_operands,
		span<const std::shared_ptr<buffer>> scratch_operands,
		const launch_context &context
	) const override;

private:
	kernel_layout m_layout;
	launcher_type m_launcher;
};

} // namespace cuda
} // namespace rexlib

#include "elementwise_program.inl"
