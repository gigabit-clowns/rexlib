// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/random/fold_in_key_functor.hpp>
#include <rexlib/ops/random/fold_in_key_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	fold_in_key,
	elementwise_program_builder<
		ops::fold_in_key_operation,
		functor_elementwise_launchers<
			ops::fold_in_key_operation,
			portable::fold_in_key_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
