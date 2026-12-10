// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/compare/greater_functor.hpp>
#include <rexlib/ops/compare/greater_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	greater,
	elementwise_program_builder<
		ops::greater_operation,
		functor_elementwise_launchers<
			ops::greater_operation,
			portable::greater_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
