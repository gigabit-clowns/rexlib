// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"
#include "ctf_transfer_rows_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/central_slice/slice_matching_program_builder.hpp" // editorconfig-checker-disable-line
#include "../../skeletons/central_slice/slice_shell_statistic.hpp"

#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

using correlate_ctf_slices_program_builder = slice_matching_program_builder<
	em::correlate_ctf_slices_operation,
	ctf_transfer,
	slice_shell_statistic,
	ctf_transfer_rows_launchers
>;

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	correlate_ctf_slices,
	correlate_ctf_slices_program_builder
);

} // namespace cuda
} // namespace rexlib
