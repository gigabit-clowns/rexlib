// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/logical/logical_not_functor.hpp>
#include <rexlib/ops/logical/logical_not_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	logical_not,
	elementwise_program_builder<
		ops::logical_not_operation,
		functor_elementwise_launchers<
			ops::logical_not_operation,
			portable::logical_not_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
