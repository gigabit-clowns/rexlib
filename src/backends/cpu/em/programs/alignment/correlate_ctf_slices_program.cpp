// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>

#include <backends/cpu/em/skeletons/central_slice/ctf_transfer.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_shell_statistic.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	correlate_ctf_slices,
	slice_matching_program_builder<
		em::correlate_ctf_slices_operation,
		ctf_transfer,
		slice_shell_statistic
	>
);

} // namespace cpu
} // namespace rexlib
