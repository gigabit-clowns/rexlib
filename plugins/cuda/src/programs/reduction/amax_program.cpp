// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/amax_reducer.hpp>
#include <rexlib/ops/reduction/amax_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	amax,
	reduction_program_builder<
		ops::amax_operation,
		reducer_reduction_launchers<ops::amax_operation, portable::amax_reducer>
	>
);

} // namespace cuda
} // namespace rexlib
