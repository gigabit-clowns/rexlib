// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_resize/half_spectrum_resize_kernel.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for the sampling
 * of half spectra on another extent.
 */
struct half_spectrum_resize_kernel_factory
{
	/**
	 * @brief Make the batch element kernel of a program.
	 *
	 * @tparam Op The operation. Its input and its output are half spectra
	 * of two or three core axes.
	 * @tparam Element The element type of both operands.
	 * @param operation The operation. Not read.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return half_spectrum_resize_kernel<Element> The kernel.
	 */
	template <typename Op, typename Element>
	half_spectrum_resize_kernel<Element> operator()(
		const Op &operation,
		type_list<Element> output_types,
		type_list<Element> input_types,
		const batched_core_layout_plan &plan
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_resize_kernel_factory.inl"
