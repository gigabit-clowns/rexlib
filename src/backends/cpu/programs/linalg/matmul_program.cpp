// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/linalg/matmul_operation.hpp>

#include <backends/cpu/dispatch/program_builder_registration_macros.hpp>
#include <backends/cpu/libraries/eigen/gemm/eigen_gemm.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_matrix_product.hpp>

namespace rexlib
{
namespace cpu
{

REXLIB_REGISTER_CPU_PROGRAM_BUILDER(
	matmul,
	batched_core_program_builder<
		ops::matmul_operation,
		matrix_matrix_product<eigen_gemm>,
		eigen_gemm::supports
	>
);

} // namespace cpu
} // namespace rexlib
