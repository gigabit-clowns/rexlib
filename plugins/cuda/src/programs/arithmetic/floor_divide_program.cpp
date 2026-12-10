// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/floor_divide_functor.hpp>
#include <rexlib/ops/arithmetic/floor_divide_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	floor_divide,
	elementwise_program_builder<
		ops::floor_divide_operation,
		functor_elementwise_launchers<
			ops::floor_divide_operation,
			portable::floor_divide_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
