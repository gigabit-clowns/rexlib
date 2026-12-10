// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/cos_functor.hpp>
#include <rexlib/ops/trigonometric/cos_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	cos,
	elementwise_program_builder<
		ops::cos_operation,
		functor_elementwise_launchers<ops::cos_operation, portable::cos_functor>
	>
);

} // namespace cuda
} // namespace rexlib
