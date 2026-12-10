// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/trigonometric/asin_functor.hpp>
#include <rexlib/ops/trigonometric/asin_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	asin,
	elementwise_program_builder<
		ops::asin_operation,
		functor_elementwise_launchers<
			ops::asin_operation,
			portable::asin_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
