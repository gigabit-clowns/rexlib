// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/divmod_functor.hpp>
#include <rexlib/ops/arithmetic/divmod_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	divmod,
	elementwise_program_builder<
		ops::divmod_operation,
		functor_elementwise_launchers<ops::divmod_operation, portable::divmod_functor>
	>
);

} // namespace cuda
} // namespace rexlib
