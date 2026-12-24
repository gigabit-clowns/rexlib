// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for the averages
 * of a half spectrum over its frequency shells.
 *
 * @tparam Tally What is averaged, as half_spectrum_radial_average_kernel
 * takes it.
 */
template <typename Tally>
struct half_spectrum_radial_average_kernel_factory
{
	/**
	 * @brief Make the batch element kernel of a program.
	 *
	 * @tparam Op The operation. Its input is a half spectrum of two or
	 * three core axes, and its output has one element per shell.
	 * @tparam Out The type of the averages.
	 * @tparam In The type of the half spectrum.
	 * @param operation The operation. Not read.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return half_spectrum_radial_average_kernel<Tally, Out, In> The kernel.
	 */
	template <typename Op, typename Out, typename In>
	half_spectrum_radial_average_kernel<Tally, Out, In> operator()(
		const Op &operation,
		type_list<Out> output_types,
		type_list<In> input_types,
		const batched_core_layout_plan &plan
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_radial_average_kernel_factory.inl"
