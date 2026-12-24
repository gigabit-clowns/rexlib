// SPDX-License-Identifier: GPL-3.0-only

#include "../../../skeletons/elementwise/parametric_functor_elementwise_launch.hpp" // editorconfig-checker-disable-line

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_radial_count_3d_functor.hpp> // editorconfig-checker-disable-line
#include <rexlib/em/ops/spectrum/half_spectrum_radial_count_3d_operation.hpp>

#include <cstddef>

template struct rexlib::cuda::parametric_functor_elementwise_launchers<
	rexlib::em::half_spectrum_radial_count_3d_operation,
	rexlib::portable::half_spectrum_radial_count_3d_functor,
	rexlib::cuda::core_index_tag,
	std::size_t
>;
