// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/power/log_functor.hpp>
#include <rexlib/ops/power/log_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	log,
	elementwise_program_builder<
		ops::log_operation,
		functor_elementwise_launchers<ops::log_operation, portable::log_functor>
	>
);

} // namespace cuda
} // namespace rexlib
