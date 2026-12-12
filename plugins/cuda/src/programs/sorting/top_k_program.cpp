// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/top_selection/order_top_selection_launchers.hpp"
#include "../../skeletons/top_selection/top_selection_program_builder.hpp"

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	top_k,
	top_selection_program_builder<
		ops::top_k_operation,
		order_top_selection_launchers<
			ops::top_k_operation,
			portable::larger_first
		>
	>
);

} // namespace cuda
} // namespace rexlib
