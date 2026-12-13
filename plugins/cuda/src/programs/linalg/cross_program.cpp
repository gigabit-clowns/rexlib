// SPDX-License-Identifier: GPL-3.0-only

#include "cross_launchers.hpp"

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/batched_core/batched_core_program_builder.hpp"

#include <rexlib/ops/linalg/cross_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	cross,
	batched_core_program_builder<ops::cross_operation, cross_launchers>
);

} // namespace cuda
} // namespace rexlib
