// SPDX-License-Identifier: GPL-3.0-only

#include "ctf_transfer.hpp"
#include "ctf_transfer_rows_launchers.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/central_slice/slice_likelihood_statistic.hpp"
#include "../../skeletons/central_slice/slice_matching_program_builder.hpp" // editorconfig-checker-disable-line

#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

using match_ctf_slices_likelihood_program_builder =
	slice_matching_program_builder<
		em::match_ctf_slices_likelihood_operation,
		ctf_transfer,
		slice_likelihood_statistic,
		ctf_transfer_rows_launchers
	>;

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	match_ctf_slices_likelihood,
	match_ctf_slices_likelihood_program_builder
);

} // namespace cuda
} // namespace rexlib
