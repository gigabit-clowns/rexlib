// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/selection/clip_functor.hpp>
#include <rexlib/ops/selection/clip_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	clip,
	elementwise_program_builder<
		ops::clip_operation,
		functor_elementwise_launchers<ops::clip_operation, portable::clip_functor>
	>
);

} // namespace cuda
} // namespace rexlib
