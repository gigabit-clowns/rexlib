// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/any_reducer.hpp>
#include <rexlib/ops/reduction/any_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	any,
	reduction_program_builder<
		ops::any_operation,
		reducer_reduction_launchers<ops::any_operation, portable::any_reducer>
	>
);

} // namespace cuda
} // namespace rexlib
