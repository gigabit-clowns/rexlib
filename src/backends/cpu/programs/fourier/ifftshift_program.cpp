// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/fourier/ifftshift_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/skeletons/roll/roll_program_builder.hpp>

#include <rexlib/backends/portable/programs/fourier/fftshift_shift.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	ifftshift,
	roll_program_builder<
		ops::ifftshift_operation,
		portable::ifftshift_shift_policy
	>
);

} // namespace cpu
} // namespace rexlib
