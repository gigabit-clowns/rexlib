// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/scan/reducer_scan_launchers.hpp"
#include "../../skeletons/scan/scan_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	cumulative_sum,
	scan_program_builder<
		ops::cumulative_sum_operation,
		reducer_scan_launchers<
			ops::cumulative_sum_operation,
			portable::sum_reducer
		>
	>
);

} // namespace cuda
} // namespace rexlib
