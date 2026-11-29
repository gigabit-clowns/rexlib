// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_product_conjugation.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel of the batched core skeleton that multiplies two matrices
 * per batch element.
 *
 * It holds the product a matrix product algorithm prepared for the cores of
 * the operands, so everything the algorithm decides from their extents and
 * strides is decided once per program.
 *
 * @tparam Product The prepared product of a matrix product algorithm, such
 * as eigen_gemm::product_type. It is constructed from the cores of the
 * output, the left operand and the right operand, each a matrix, and from
 * the conjugation. It multiplies when invoked as product(out, left, right)
 * with the operands of a batch element.
 */
template <typename Product>
class matrix_product_kernel
{
public:
	/**
	 * @brief Prepare the product of an m by k matrix and a k by n matrix.
	 *
	 * @param out_core The core of the output, of extents {m, n}.
	 * @param left_core The core of the left operand, of extents {m, k}.
	 * @param right_core The core of the right operand, of extents {k, n}.
	 * @param conjugation Which operand is conjugated before the product.
	 */
	matrix_product_kernel(
		const operand_core &out_core,
		const operand_core &left_core,
		const operand_core &right_core,
		matrix_product_conjugation conjugation
	);

	/**
	 * @brief Multiply the matrices of a batch element.
	 *
	 * @tparam T The element type of the three operands.
	 * @param plan The planned iteration. Not read.
	 * @param inner The schedule of the work inside a batch element. Not
	 * read: a product is not spread.
	 * @param out The output of the batch element.
	 * @param left The left operand of the batch element.
	 * @param right The right operand of the batch element.
	 */
	template <typename T>
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		T *out,
		const T *left,
		const T *right
	) const;

	/**
	 * @brief Get the cost of one product.
	 *
	 * @return std::size_t The number of multiplications of one product,
	 * and at least one.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get how much of the work of one product may be spread.
	 *
	 * @return std::size_t Always zero.
	 */
	std::size_t get_inner_count() const noexcept;

private:
	Product m_product;
	std::size_t m_cost;
};

} // namespace cpu
} // namespace rexlib

#include "matrix_product_kernel.inl"
