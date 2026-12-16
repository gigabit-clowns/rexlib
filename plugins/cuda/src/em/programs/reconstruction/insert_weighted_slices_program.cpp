// SPDX-License-Identifier: GPL-3.0-only

#include "insert_weighted_slices_launchers.hpp"
#include "spectrum_sample_weight.hpp"

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/central_slice/slice_insertion_program_builder.hpp" // editorconfig-checker-disable-line

#include <rexlib/em/ops/reconstruction/insert_weighted_slices_operation.hpp>

namespace rexlib
{
namespace cuda
{

namespace
{

using insert_weighted_slices_program_builder = slice_insertion_program_builder<
	em::insert_weighted_slices_operation,
	spectrum_sample_weight,
	insert_weighted_slices_prepare_launchers
>;

} // anonymous namespace

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	insert_weighted_slices,
	insert_weighted_slices_program_builder
);

} // namespace cuda
} // namespace rexlib
