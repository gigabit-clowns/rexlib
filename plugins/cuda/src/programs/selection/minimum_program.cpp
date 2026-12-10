// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/selection/minimum_functor.hpp>
#include <rexlib/ops/selection/minimum_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	minimum,
	elementwise_program_builder<
		ops::minimum_operation,
		functor_elementwise_launchers<
			ops::minimum_operation,
			portable::minimum_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
