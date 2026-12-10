// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/power/exp2_functor.hpp>
#include <rexlib/ops/power/exp2_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	exp2,
	elementwise_program_builder<
		ops::exp2_operation,
		functor_elementwise_launchers<
			ops::exp2_operation,
			portable::exp2_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
