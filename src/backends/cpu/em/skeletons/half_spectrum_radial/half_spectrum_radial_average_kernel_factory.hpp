// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for the averages
 * of one or several half spectra over their frequency shells.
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
	 * @tparam Op The operation. Its inputs are half spectra of two or three
	 * core axes, and its output has one element per shell.
	 * @tparam Out The type of the averages.
	 * @tparam Ins The type of each half spectrum.
	 * @param operation The operation. Not read.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return half_spectrum_radial_average_kernel<Tally, Out, Ins...> The
	 * kernel.
	 */
	template <typename Op, typename Out, typename... Ins>
	half_spectrum_radial_average_kernel<Tally, Out, Ins...> operator()(
		const Op &operation,
		type_list<Out> output_types,
		type_list<Ins...> input_types,
		const batched_core_layout_plan &plan
	) const noexcept;

private:
	template <typename Out, typename... Ins, std::size_t... Indices>
	static half_spectrum_radial_average_kernel<Tally, Out, Ins...> make_kernel(
		type_list<Ins...> input_types,
		std::index_sequence<Indices...> indices,
		const batched_core_layout_plan &plan
	) noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_radial_average_kernel_factory.inl"
