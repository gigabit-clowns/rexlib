// SPDX-License-Identifier: GPL-3.0-only

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/half_spectrum_radial/half_spectrum_radial_average_launchers.hpp" // editorconfig-checker-disable-line
#include "../../skeletons/half_spectrum_radial/half_spectrum_radial_average_program_builder.hpp" // editorconfig-checker-disable-line

#include <rexlib/em/ops/spectrum/half_spectrum_radial_cross_power_2d_operation.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	half_spectrum_radial_cross_power_2d,
	half_spectrum_radial_average_program_builder<
		em::half_spectrum_radial_cross_power_2d_operation,
		half_spectrum_radial_average_launchers<
			em::half_spectrum_radial_cross_power_2d_operation,
			half_spectrum_cross_power_tally,
			2
		>
	>
);

} // namespace cuda
} // namespace rexlib
