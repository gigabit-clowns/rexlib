// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/selection/where_functor.hpp>
#include <rexlib/ops/selection/where_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	where,
	elementwise_program_builder<
		ops::where_operation,
		functor_elementwise_launchers<ops::where_operation, portable::where_functor>
	>
);

} // namespace cuda
} // namespace rexlib
