// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/elementwise/elementwise_program_builder.hpp"
#include "../../skeletons/elementwise/functor_elementwise_launchers.hpp"

#include <rexlib/backends/portable/programs/logical/is_nan_functor.hpp>
#include <rexlib/ops/logical/is_nan_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	is_nan,
	elementwise_program_builder<
		ops::is_nan_operation,
		functor_elementwise_launchers<ops::is_nan_operation, portable::is_nan_functor>
	>
);

} // namespace cuda
} // namespace rexlib
