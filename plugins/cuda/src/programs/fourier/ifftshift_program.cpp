// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/roll/roll_program_builder.hpp"

#include <rexlib/backends/portable/programs/fourier/fftshift_shift.hpp>
#include <rexlib/ops/fourier/ifftshift_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	ifftshift,
	roll_program_builder<
		ops::ifftshift_operation,
		portable::ifftshift_shift_policy
	>
);

} // namespace cuda
} // namespace rexlib
