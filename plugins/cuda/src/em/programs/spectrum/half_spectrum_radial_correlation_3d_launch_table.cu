// SPDX-License-Identifier: GPL-3.0-only

#include "../../skeletons/half_spectrum_radial/half_spectrum_correlation_tally.hpp" // editorconfig-checker-disable-line
#include "../../skeletons/half_spectrum_radial/half_spectrum_radial_average_launch.hpp" // editorconfig-checker-disable-line

#include <rexlib/em/ops/spectrum/half_spectrum_radial_correlation_3d_operation.hpp> // editorconfig-checker-disable-line

template struct rexlib::cuda::half_spectrum_radial_average_launchers<
	rexlib::em::half_spectrum_radial_correlation_3d_operation,
	rexlib::cuda::half_spectrum_correlation_tally,
	3
>;
