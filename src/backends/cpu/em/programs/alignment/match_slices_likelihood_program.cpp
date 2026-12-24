// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/match_slices_likelihood_operation.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_likelihood_statistic.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_program_builder.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/statistic_without_transfer.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/unit_transfer.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	match_slices_likelihood,
	slice_matching_program_builder<
		em::match_slices_likelihood_operation,
		unit_transfer,
		statistic_without_transfer<slice_likelihood_statistic>
	>
);

} // namespace cpu
} // namespace rexlib
