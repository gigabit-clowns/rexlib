// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_product_kernel.hpp>

#include <rexlib/core/meta/type_list.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of the batched core skeleton for the product of
 * a matrix by a vector.
 *
 * An m by k matrix times a vector of k elements gives a vector of m
 * elements. Both vectors are multiplied as matrices of one column.
 *
 * @tparam Gemm The matrix product algorithm, such as @ref eigen_gemm. Its
 * product_type names, for an element type, the product it prepares, as
 * @ref matrix_product_kernel describes.
 */
template <typename Gemm>
class matrix_vector_product
{
public:
	/**
	 * @brief Make the kernel of a planned product.
	 *
	 * @tparam Op The operation.
	 * @tparam T The element type of the three operands.
	 * @param operation The operation. Not read.
	 * @param output_types The element type of the output.
	 * @param input_types The element types of the inputs.
	 * @param plan The planned iteration, whose cores the product is
	 * prepared for.
	 * @return The kernel.
	 */
	template <typename Op, typename T>
	matrix_product_kernel<typename Gemm::template product_type<T>>
	operator()(
		const Op &operation,
		type_list<T> output_types,
		type_list<T, T> input_types,
		const batched_core_layout_plan &plan
	) const;
};

} // namespace cpu
} // namespace rexlib

#include "matrix_vector_product.inl"
