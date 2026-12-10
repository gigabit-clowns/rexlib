// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/asinh_functor.hpp>
#include <rexlib/ops/trigonometric/asinh_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	asinh,
	elementwise_program_builder<
		ops::asinh_operation,
		functor_elementwise_launchers<
			ops::asinh_operation,
			portable::asinh_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
