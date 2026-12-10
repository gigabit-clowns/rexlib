// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/compare/equal_functor.hpp>
#include <rexlib/ops/compare/equal_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	equal,
	elementwise_program_builder<
		ops::equal_operation,
		functor_elementwise_launchers<ops::equal_operation, portable::equal_functor>
	>
);

} // namespace cuda
} // namespace rexlib
