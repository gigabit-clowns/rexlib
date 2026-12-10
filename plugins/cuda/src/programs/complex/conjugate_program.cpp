// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/complex/conjugate_functor.hpp>
#include <rexlib/ops/complex/conjugate_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	conjugate,
	elementwise_program_builder<
		ops::conjugate_operation,
		functor_elementwise_launchers<
			ops::conjugate_operation,
			portable::conjugate_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
