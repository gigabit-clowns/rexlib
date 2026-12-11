// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/product_reducer.hpp>
#include <rexlib/ops/reduction/product_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	product,
	reduction_program_builder<
		ops::product_operation,
		reducer_reduction_launchers<ops::product_operation, portable::product_reducer>
	>
);

} // namespace cuda
} // namespace rexlib
