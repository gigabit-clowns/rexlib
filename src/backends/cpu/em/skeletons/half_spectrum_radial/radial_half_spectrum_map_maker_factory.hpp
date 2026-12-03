// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_maker.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Maker factory of core_map_kernel_factory for the operations that
 * spread a value per frequency shell over a half spectrum.
 */
struct radial_half_spectrum_map_maker_factory
{
	/**
	 * @brief Make the maker of a program.
	 *
	 * @tparam Op The operation. Its parameters name the extent of the
	 * signal, and its input has one element per shell.
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return radial_half_spectrum_map_maker The maker.
	 */
	template <typename Op, typename... Outs, typename... Ins>
	radial_half_spectrum_map_maker operator()(
		const Op &operation,
		type_list<Outs...> output_types,
		type_list<Ins...> input_types,
		const batched_core_layout_plan &plan
	) const noexcept;
};

} // namespace cpu
} // namespace rexlib

#include "radial_half_spectrum_map_maker_factory.inl"
