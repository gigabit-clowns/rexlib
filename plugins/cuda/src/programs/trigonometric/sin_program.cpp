// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/sin_functor.hpp>
#include <rexlib/ops/trigonometric/sin_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	sin,
	elementwise_program_builder<
		ops::sin_operation,
		functor_elementwise_launchers<ops::sin_operation, portable::sin_functor>
	>
);

} // namespace cuda
} // namespace rexlib
