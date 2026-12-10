// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	add,
	elementwise_program_builder<
		ops::add_operation,
		functor_elementwise_launchers<ops::add_operation, portable::add_functor>
	>
);

} // namespace cuda
} // namespace rexlib
