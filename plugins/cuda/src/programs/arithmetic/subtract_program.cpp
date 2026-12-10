// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/subtract_functor.hpp>
#include <rexlib/ops/arithmetic/subtract_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	subtract,
	elementwise_program_builder<
		ops::subtract_operation,
		functor_elementwise_launchers<
			ops::subtract_operation,
			portable::subtract_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
