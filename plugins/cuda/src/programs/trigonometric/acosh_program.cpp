// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/acosh_functor.hpp>
#include <rexlib/ops/trigonometric/acosh_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	acosh,
	elementwise_program_builder<
		ops::acosh_operation,
		functor_elementwise_launchers<
			ops::acosh_operation,
			portable::acosh_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
