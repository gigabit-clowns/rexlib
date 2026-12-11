// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/count_nonzero_reducer.hpp>
#include <rexlib/ops/reduction/count_nonzero_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	count_nonzero,
	reduction_program_builder<
		ops::count_nonzero_operation,
		reducer_reduction_launchers<
			ops::count_nonzero_operation,
			portable::count_nonzero_reducer
		>
	>
);

} // namespace cuda
} // namespace rexlib
