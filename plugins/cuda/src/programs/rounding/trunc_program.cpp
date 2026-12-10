// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/rounding/trunc_functor.hpp>
#include <rexlib/ops/rounding/trunc_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	trunc,
	elementwise_program_builder<
		ops::trunc_operation,
		functor_elementwise_launchers<ops::trunc_operation, portable::trunc_functor>
	>
);

} // namespace cuda
} // namespace rexlib
