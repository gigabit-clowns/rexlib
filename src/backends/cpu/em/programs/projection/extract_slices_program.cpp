// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extraction_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	extract_slices,
	slice_extraction_program_builder<em::extract_slices_operation>
);

} // namespace cpu
} // namespace rexlib
