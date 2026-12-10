// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/rounding/round_functor.hpp>
#include <rexlib/ops/rounding/round_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	round,
	elementwise_program_builder<
		ops::round_operation,
		functor_elementwise_launchers<ops::round_operation, portable::round_functor>
	>
);

} // namespace cuda
} // namespace rexlib
