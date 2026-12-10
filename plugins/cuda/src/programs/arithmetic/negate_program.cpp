// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/negate_functor.hpp>
#include <rexlib/ops/arithmetic/negate_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	negate,
	elementwise_program_builder<
		ops::negate_operation,
		functor_elementwise_launchers<ops::negate_operation, portable::negate_functor>
	>
);

} // namespace cuda
} // namespace rexlib
