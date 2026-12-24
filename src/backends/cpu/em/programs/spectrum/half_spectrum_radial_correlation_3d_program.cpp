// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_correlation_tally.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/half_spectrum_radial/half_spectrum_radial_average_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	half_spectrum_radial_correlation_3d,
	half_spectrum_radial_average_program_builder<
		em::half_spectrum_radial_correlation_3d_operation,
		half_spectrum_correlation_tally
	>
);

} // namespace cpu
} // namespace rexlib
