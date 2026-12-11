// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/mean_reducer.hpp>
#include <rexlib/ops/reduction/mean_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	mean,
	reduction_program_builder<
		ops::mean_operation,
		reducer_reduction_launchers<ops::mean_operation, portable::mean_reducer>
	>
);

} // namespace cuda
} // namespace rexlib
