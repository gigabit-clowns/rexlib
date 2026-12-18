// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"
#include "match_ctf_slices_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/central_slice/slice_matching_program_builder.hpp" // editorconfig-checker-disable-line
#include "../../skeletons/central_slice/slice_score_statistic.hpp"

#include <rexlib/em/ops/alignment/match_ctf_slices_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

using match_ctf_slices_program_builder = slice_matching_program_builder<
	em::match_ctf_slices_operation,
	ctf_transfer,
	slice_score_statistic,
	match_ctf_slices_rows_launchers
>;

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	match_ctf_slices,
	match_ctf_slices_program_builder
);

} // namespace cuda
} // namespace rexlib
