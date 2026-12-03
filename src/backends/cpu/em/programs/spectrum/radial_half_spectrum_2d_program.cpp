// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	radial_half_spectrum_2d,
	radial_half_spectrum_program_builder<em::radial_half_spectrum_2d_operation>
);

} // namespace cpu
} // namespace rexlib
