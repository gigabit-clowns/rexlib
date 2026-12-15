// SPDX-License-Identifier: GPL-3.0-only

#include "radial_half_spectrum_3d_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"
#include "../../../skeletons/core_map/core_map_program_builder.hpp"

#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The kernels of radial_half_spectrum_3d take nothing of the operation.
struct radial_half_spectrum_3d_arguments
{
	radial_half_spectrum_3d_launchers::arguments_type operator()(
		const em::radial_half_spectrum_3d_operation& /*operation*/,
		core_map_build_context& /*context*/
	) const noexcept
	{
		return {};
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	radial_half_spectrum_3d,
	core_map_program_builder<
		em::radial_half_spectrum_3d_operation,
		radial_half_spectrum_3d_launchers,
		radial_half_spectrum_3d_arguments
	>
);

} // namespace cuda
} // namespace rexlib
