// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/amin_reducer.hpp>
#include <rexlib/ops/reduction/amin_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	amin,
	reduction_program_builder<
		ops::amin_operation,
		reducer_reduction_launchers<ops::amin_operation, portable::amin_reducer>
	>
);

} // namespace cuda
} // namespace rexlib
