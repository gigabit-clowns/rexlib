// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/tan_functor.hpp>
#include <rexlib/ops/trigonometric/tan_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	tan,
	elementwise_program_builder<
		ops::tan_operation,
		functor_elementwise_launchers<
			ops::tan_operation,
			portable::tan_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
