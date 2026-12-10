// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/logical/is_inf_functor.hpp>
#include <rexlib/ops/logical/is_inf_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	is_inf,
	elementwise_program_builder<
		ops::is_inf_operation,
		functor_elementwise_launchers<ops::is_inf_operation, portable::is_inf_functor>
	>
);

} // namespace cuda
} // namespace rexlib
