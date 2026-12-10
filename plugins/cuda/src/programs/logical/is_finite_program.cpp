// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/logical/is_finite_functor.hpp>
#include <rexlib/ops/logical/is_finite_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	is_finite,
	elementwise_program_builder<
		ops::is_finite_operation,
		functor_elementwise_launchers<
			ops::is_finite_operation,
			portable::is_finite_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
