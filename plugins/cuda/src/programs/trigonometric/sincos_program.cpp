// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/sincos_functor.hpp>
#include <rexlib/ops/trigonometric/sincos_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	sincos,
	elementwise_program_builder<
		ops::sincos_operation,
		functor_elementwise_launchers<
			ops::sincos_operation,
			portable::sincos_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
