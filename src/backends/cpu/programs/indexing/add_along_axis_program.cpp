// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/indexing/add_along_axis_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/scatter/scatter_program_builder.hpp>

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	add_along_axis,
	scatter_program_builder<
		ops::add_along_axis_operation,
		portable::sum_reducer
	>
);

} // namespace cpu
} // namespace rexlib
