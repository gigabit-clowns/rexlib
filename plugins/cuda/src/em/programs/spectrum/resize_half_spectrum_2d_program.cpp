// SPDX-License-Identifier: GPL-3.0-only

#include "resize_half_spectrum_2d_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"
#include "../../../skeletons/core_map/core_map_program_builder.hpp"

#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The kernels of resize_half_spectrum_2d take nothing of the operation.
struct resize_half_spectrum_2d_arguments
{
	resize_half_spectrum_2d_launchers::arguments_type operator()(
		const em::resize_half_spectrum_2d_operation& /*operation*/,
		core_map_build_context& /*context*/
	) const noexcept
	{
		return {};
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	resize_half_spectrum_2d,
	core_map_program_builder<
		em::resize_half_spectrum_2d_operation,
		resize_half_spectrum_2d_launchers,
		resize_half_spectrum_2d_arguments
	>
);

} // namespace cuda
} // namespace rexlib
