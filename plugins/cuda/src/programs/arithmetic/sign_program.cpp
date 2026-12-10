// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/sign_functor.hpp>
#include <rexlib/ops/arithmetic/sign_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	sign,
	elementwise_program_builder<
		ops::sign_operation,
		functor_elementwise_launchers<ops::sign_operation, portable::sign_functor>
	>
);

} // namespace cuda
} // namespace rexlib
