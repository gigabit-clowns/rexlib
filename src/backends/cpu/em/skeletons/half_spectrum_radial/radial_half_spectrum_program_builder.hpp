// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_maker_factory.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/core_map_kernel_factory.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that spread a value per
 * frequency shell over a half spectrum.
 *
 * @tparam Op The operation. Its parameters name the extent of the signal,
 * its input has one element per shell, and its output is a half spectrum
 * of two or three core axes.
 */
template <typename Op>
using radial_half_spectrum_program_builder = batched_core_program_builder<
	Op,
	core_map_kernel_factory<
		radial_half_spectrum_map_maker_factory,
		multidimensional_index_tag
	>,
	rule_always_supported,
	multidimensional_index_tag
>;

} // namespace cpu
} // namespace rexlib
