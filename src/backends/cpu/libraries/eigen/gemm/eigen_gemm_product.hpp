// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_scalar.hpp>
#include <backends/cpu/libraries/eigen/gemm/resolve_eigen_gemm.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/skeletons/matrix_product/matrix_product_conjugation.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The product of two matrices of given cores, computed by Eigen.
 *
 * How Eigen maps the operands is decided when the product is constructed,
 * so multiplying costs no further decision. Eigen computes in the scalar
 * @ref eigen_gemm_scalar gives, so an integer product wraps to @p T.
 *
 * @tparam T The element type of the three operands. One that
 * is_eigen_scalar admits.
 */
template <typename T>
class eigen_gemm_product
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
	eigen_gemm_product(
		const operand_core &out_core,
		const operand_core &left_core,
		const operand_core &right_core,
		matrix_product_conjugation conjugation
	);

	/**
	 * @brief Multiply two matrices.
	 *
	 * @param out The output, which overlaps neither operand.
	 * @param left The left operand.
	 * @param right The right operand.
	 */
	void operator()(T *out, const T *left, const T *right) const;

private:
	/// The scalar Eigen computes in.
	using scalar_type = typename eigen_gemm_scalar<T>::type;

	operand_core m_out_core;
	operand_core m_left_core;
	operand_core m_right_core;
	eigen_gemm_function_type<scalar_type> m_function;
};

} // namespace cpu
} // namespace rexlib

#include "eigen_gemm_product.inl"
