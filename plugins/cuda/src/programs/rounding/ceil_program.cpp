// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/rounding/ceil_functor.hpp>
#include <rexlib/ops/rounding/ceil_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	ceil,
	elementwise_program_builder<
		ops::ceil_operation,
		functor_elementwise_launchers<ops::ceil_operation, portable::ceil_functor>
	>
);

} // namespace cuda
} // namespace rexlib
