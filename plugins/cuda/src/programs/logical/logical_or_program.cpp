// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/logical/logical_or_functor.hpp>
#include <rexlib/ops/logical/logical_or_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	logical_or,
	elementwise_program_builder<
		ops::logical_or_operation,
		functor_elementwise_launchers<
			ops::logical_or_operation,
			portable::logical_or_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
