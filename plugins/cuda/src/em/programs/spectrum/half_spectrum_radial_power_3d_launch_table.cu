// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/half_spectrum_radial/half_spectrum_power_tally.hpp" // editorconfig-checker-disable-line
#include "../../skeletons/half_spectrum_radial/half_spectrum_radial_average_launch.hpp" // editorconfig-checker-disable-line

#include <rexlib/em/ops/spectrum/half_spectrum_radial_power_3d_operation.hpp>

template struct rexlib::cuda::half_spectrum_radial_average_launchers<
	rexlib::em::half_spectrum_radial_power_3d_operation,
	rexlib::cuda::half_spectrum_power_tally,
	3
>;
