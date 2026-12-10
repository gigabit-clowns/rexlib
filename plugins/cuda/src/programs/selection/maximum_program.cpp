// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/selection/maximum_functor.hpp>
#include <rexlib/ops/selection/maximum_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	maximum,
	elementwise_program_builder<
		ops::maximum_operation,
		functor_elementwise_launchers<
			ops::maximum_operation,
			portable::maximum_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
