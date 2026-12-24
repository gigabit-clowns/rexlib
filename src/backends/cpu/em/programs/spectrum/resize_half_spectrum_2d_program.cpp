// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/spectrum/resize_half_spectrum_2d_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/em/skeletons/half_spectrum_resize/half_spectrum_resize_program_builder.hpp> // editorconfig-checker-disable-line

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	resize_half_spectrum_2d,
	half_spectrum_resize_program_builder<
		em::resize_half_spectrum_2d_operation
	>
);

} // namespace cpu
} // namespace rexlib
