// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/power/expm1_functor.hpp>
#include <rexlib/ops/power/expm1_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	expm1,
	elementwise_program_builder<
		ops::expm1_operation,
		functor_elementwise_launchers<
			ops::expm1_operation,
			portable::expm1_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
