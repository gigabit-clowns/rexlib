// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/complex/angle_functor.hpp>
#include <rexlib/ops/complex/angle_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	angle,
	elementwise_program_builder<
		ops::angle_operation,
		functor_elementwise_launchers<ops::angle_operation, portable::angle_functor>
	>
);

} // namespace cuda
} // namespace rexlib
