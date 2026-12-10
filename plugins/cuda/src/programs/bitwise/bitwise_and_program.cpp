// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/bitwise/bitwise_and_functor.hpp>
#include <rexlib/ops/bitwise/bitwise_and_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	bitwise_and,
	elementwise_program_builder<
		ops::bitwise_and_operation,
		functor_elementwise_launchers<
			ops::bitwise_and_operation,
			portable::bitwise_and_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
