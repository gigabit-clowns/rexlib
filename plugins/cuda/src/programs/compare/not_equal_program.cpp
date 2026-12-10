// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/compare/not_equal_functor.hpp>
#include <rexlib/ops/compare/not_equal_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	not_equal,
	elementwise_program_builder<
		ops::not_equal_operation,
		functor_elementwise_launchers<
			ops::not_equal_operation,
			portable::not_equal_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
