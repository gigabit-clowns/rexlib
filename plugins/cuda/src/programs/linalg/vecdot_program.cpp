// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	vecdot,
	reduction_program_builder<
		ops::vecdot_operation,
		reducer_reduction_launchers<
			ops::vecdot_operation,
			portable::vecdot_reducer
		>
	>
);

} // namespace cuda
} // namespace rexlib
