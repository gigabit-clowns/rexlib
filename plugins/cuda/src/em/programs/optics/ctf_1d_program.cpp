// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_1d_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../../skeletons/core_map/core_map_build_context.hpp"
#include "../../../skeletons/core_map/core_map_program_builder.hpp"

#include <rexlib/em/ops/optics/ctf_1d_operation.hpp>
#include <rexlib/em/parameters/ctf_optics/make_ctf_phase_coefficients.hpp>

#include <tuple>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Derives what the kernels of ctf_1d take of the operation.
struct ctf_1d_arguments
{
	ctf_1d_launchers::arguments_type operator()(
		const em::ctf_1d_operation &operation,
		core_map_build_context& /*context*/
	) const
	{
		return std::make_tuple(
			em::make_ctf_phase_coefficients(
				operation.get_optics(),
				operation.get_pixel_size(),
				operation.get_parameters().get_extent()
			)
		);
	}
};

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	ctf_1d,
	core_map_program_builder<
		em::ctf_1d_operation,
		ctf_1d_launchers,
		ctf_1d_arguments
	>
);

} // namespace cuda
} // namespace rexlib
