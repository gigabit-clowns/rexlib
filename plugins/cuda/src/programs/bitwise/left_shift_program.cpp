// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/bitwise/left_shift_functor.hpp>
#include <rexlib/ops/bitwise/left_shift_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	left_shift,
	elementwise_program_builder<
		ops::left_shift_operation,
		functor_elementwise_launchers<
			ops::left_shift_operation,
			portable::left_shift_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
