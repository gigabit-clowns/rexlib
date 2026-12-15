// SPDX-License-Identifier: GPL-3.0-only

#include "translate_half_spectrum_2d_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"
#include "../../../skeletons/core_map/core_map_program_builder.hpp"

#include <rexlib/em/ops/spectrum/translate_half_spectrum_2d_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

/// The kernels of translate_half_spectrum_2d take nothing of the operation.
struct translate_half_spectrum_2d_arguments
{
	translate_half_spectrum_2d_launchers::arguments_type operator()(
		const em::translate_half_spectrum_2d_operation& /*operation*/,
		core_map_build_context& /*context*/
	) const noexcept
	{
		return {};
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	translate_half_spectrum_2d,
	core_map_program_builder<
		em::translate_half_spectrum_2d_operation,
		translate_half_spectrum_2d_launchers,
		translate_half_spectrum_2d_arguments
	>
);

} // namespace cuda
} // namespace rexlib
