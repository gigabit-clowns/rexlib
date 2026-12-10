// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/floating_point/copysign_functor.hpp>
#include <rexlib/ops/floating_point/copysign_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	copysign,
	elementwise_program_builder<
		ops::copysign_operation,
		functor_elementwise_launchers<
			ops::copysign_operation,
			portable::copysign_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
