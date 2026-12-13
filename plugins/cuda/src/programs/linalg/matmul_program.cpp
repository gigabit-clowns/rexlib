// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_product_support.hpp"

#include "../../dispatch/program_builder_registration_macros.hpp"
#include "../../skeletons/reduction/reducer_reduction_launchers.hpp"
#include "../../skeletons/reduction/reduction_program_builder.hpp"
#include "../../skeletons/reduction/reduction_space.hpp"

#include <rexlib/backends/portable/programs/reduction/dot_reducer.hpp>
#include <rexlib/ops/linalg/matmul_operation.hpp>

namespace rexlib
{
namespace cuda
{

REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	matmul,
	reduction_program_builder<
		ops::matmul_operation,
		reducer_reduction_launchers<
			ops::matmul_operation,
			portable::dot_reducer,
			no_index_tag,
			matrix_product_support
		>,
		core_contraction_space
	>
);

} // namespace cuda
} // namespace rexlib
