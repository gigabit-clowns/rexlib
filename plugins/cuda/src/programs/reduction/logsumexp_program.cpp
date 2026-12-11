// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/logsumexp_reducer.hpp>
#include <rexlib/ops/reduction/logsumexp_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	logsumexp,
	reduction_program_builder<
		ops::logsumexp_operation,
		reducer_reduction_launchers<
			ops::logsumexp_operation,
			portable::logsumexp_reducer
		>
	>
);

} // namespace cuda
} // namespace rexlib
