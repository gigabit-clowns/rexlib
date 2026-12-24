// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_kernel_factory.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that average one or several
 * half spectra over their frequency shells.
 *
 * @tparam Op The operation. Its inputs are half spectra of two or three
 * core axes, and its output has one element per shell.
 * @tparam Tally What is averaged, as half_spectrum_radial_average_kernel
 * takes it.
 */
template <typename Op, typename Tally>
using half_spectrum_radial_average_program_builder =
	batched_core_program_builder<
		Op,
		half_spectrum_radial_average_kernel_factory<Tally>
	>;

} // namespace cpu
} // namespace rexlib
