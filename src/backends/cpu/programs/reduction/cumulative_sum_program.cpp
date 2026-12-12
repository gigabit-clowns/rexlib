// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/scan/scan_program_builder.hpp>

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	cumulative_sum,
	scan_program_builder<
		ops::cumulative_sum_operation,
		portable::sum_reducer
	>
);

} // namespace cpu
} // namespace rexlib
