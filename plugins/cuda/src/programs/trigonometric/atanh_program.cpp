// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/atanh_functor.hpp>
#include <rexlib/ops/trigonometric/atanh_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	atanh,
	elementwise_program_builder<
		ops::atanh_operation,
		functor_elementwise_launchers<
			ops::atanh_operation,
			portable::atanh_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
