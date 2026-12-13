// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_product_support.hpp"

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"
#include "../../skeletons/reduction/reduction_space.hpp"

#include <rexlib/backends/portable/programs/reduction/vecdot_reducer.hpp>
#include <rexlib/ops/linalg/vecmat_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	vecmat,
	reduction_program_builder<
		ops::vecmat_operation,
		reducer_reduction_launchers<
			ops::vecmat_operation,
			portable::vecdot_reducer,
			no_index_tag,
			matrix_product_support
		>,
		core_contraction_space
	>
);

} // namespace cuda
} // namespace rexlib
