// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduce_map/reduce_map_program_builder.hpp"
#include "../../skeletons/reduce_map/reducer_map_launchers.hpp"

#include <rexlib/backends/portable/programs/power/softmax_map_functor.hpp>
#include <rexlib/backends/portable/programs/power/softmax_statistics_reducer.hpp> // editorconfig-checker-disable-line
#include <rexlib/ops/power/softmax_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	softmax,
	reduce_map_program_builder<
		ops::softmax_operation,
		reducer_map_launchers<
			ops::softmax_operation,
			portable::softmax_statistics_reducer,
			portable::softmax_map_functor
		>
	>
);

} // namespace cuda
} // namespace rexlib
