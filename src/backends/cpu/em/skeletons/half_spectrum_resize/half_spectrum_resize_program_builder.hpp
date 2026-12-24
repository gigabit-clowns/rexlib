// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/half_spectrum_resize/half_spectrum_resize_kernel_factory.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

/**
 * @brief Program builder for the operations that sample half spectra on
 * another extent.
 *
 * @tparam Op The operation. Its input and its output are half spectra of
 * two or three core axes.
 */
template <typename Op>
using half_spectrum_resize_program_builder =
	batched_core_program_builder<Op, half_spectrum_resize_kernel_factory>;

} // namespace cpu
} // namespace rexlib
