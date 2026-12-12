// SPDX-License-Identifier: GPL-3.0-only

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../loops/element_index_tags.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"

#include <rexlib/backends/portable/programs/reduction/argmax_reducer.hpp>
#include <rexlib/ops/reduction/argmax_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	argmax,
	reduction_program_builder<
		ops::argmax_operation,
		reducer_reduction_launchers<
			ops::argmax_operation,
			portable::argmax_reducer,
			linear_index_tag
		>
	>
);

} // namespace cuda
} // namespace rexlib
