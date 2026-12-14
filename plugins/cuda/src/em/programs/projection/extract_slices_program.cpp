// SPDX-License-Identifier: GPL-3.0-only

#include "../../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/central_slice/slice_extraction_program_builder.hpp" // editorconfig-checker-disable-line

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	extract_slices,
	slice_extraction_program_builder
);

} // namespace cuda
} // namespace rexlib
