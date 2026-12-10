// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/hypot_functor.hpp>
#include <rexlib/ops/trigonometric/hypot_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	hypot,
	elementwise_program_builder<
		ops::hypot_operation,
		functor_elementwise_launchers<
			ops::hypot_operation,
			portable::hypot_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
