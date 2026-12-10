// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/bitwise/right_shift_functor.hpp>
#include <rexlib/ops/bitwise/right_shift_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	right_shift,
	elementwise_program_builder<
		ops::right_shift_operation,
		functor_elementwise_launchers<
			ops::right_shift_operation,
			portable::right_shift_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
