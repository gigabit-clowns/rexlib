// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/power/log10_functor.hpp>
#include <rexlib/ops/power/log10_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	log10,
	elementwise_program_builder<
		ops::log10_operation,
		functor_elementwise_launchers<
			ops::log10_operation,
			portable::log10_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
