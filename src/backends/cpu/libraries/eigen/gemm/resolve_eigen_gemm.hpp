// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_product_conjugation.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A matrix product Eigen computes over three cores.
 *
 * @tparam T The element type of the three operands.
 */
template <typename T>
using eigen_gemm_function_type = void (*)(
	T *out,
	const T *left,
	const T *right,
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core
);

/**
 * @brief Pick the product Eigen computes best for three cores.
 *
 * Operands that are all contiguous and row-major are mapped without
 * strides. For float and double, every extent from one to four is then a
 * compile time constant of the product, so a small product is unrolled.
 *
 * Defined and instantiated in the eigen_gemm_<type>.cpp translation units,
 * for each scalar @ref eigen_gemm_scalar gives an element type
 * is_eigen_scalar admits. The header does not include Eigen.
 *
 * @tparam T The scalar of the three operands, one eigen_gemm_scalar gives.
 * @param out_core The core of the output, of extents {m, n}.
 * @param left_core The core of the left operand, of extents {m, k}.
 * @param right_core The core of the right operand, of extents {k, n}.
 * @param conjugation Which operand is conjugated before the product.
 * @return eigen_gemm_function_type<T> The product, never null. It is
 * called with the same three cores.
 */
template <typename T>
eigen_gemm_function_type<T> resolve_eigen_gemm(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core,
	matrix_product_conjugation conjugation
);

} // namespace cpu
} // namespace rexlib
