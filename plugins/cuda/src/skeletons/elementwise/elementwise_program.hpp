// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "elementwise_launcher_binder.hpp"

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
 * @tparam Indices Number of indices the kernel is handed with every
 * element.
 */
template <std::size_t Outputs, std::size_t Inputs, std::size_t Indices = 0>
class elementwise_program final
	: public stream_program
{
public:
	using launcher_type =
		bound_elementwise_launcher<Outputs, Inputs, Indices>;

	/**
	 * @brief Construct a program.
	 *
	 * @param layout The layout of the operands, the outputs first, and then
	 * of the indices.
	 * @param launcher The launcher of the kernel, for the element types of
	 * the operands: an @ref elementwise_launcher, or one that carries what
	 * its kernel takes besides the operands. Not empty.
	 */
	elementwise_program(kernel_layout layout, launcher_type launcher);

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
