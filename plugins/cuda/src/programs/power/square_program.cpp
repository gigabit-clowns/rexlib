// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/power/square_functor.hpp>
#include <rexlib/ops/power/square_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	square,
	elementwise_program_builder<
		ops::square_operation,
		functor_elementwise_launchers<
			ops::square_operation,
			portable::square_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
