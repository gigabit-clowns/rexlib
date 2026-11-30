// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/libraries/eigen/gemm/eigen_gemm_product.hpp>
#include <backends/cpu/libraries/eigen/gemm/is_eigen_scalar.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Matrix products computed by Eigen.
 */
class eigen_gemm final
{
public:
	/**
	 * @brief Whether Eigen multiplies matrices of an element type.
	 *
	 * @tparam Pivots The element types the type rule of a product resolves
	 * its pivots to. Every matrix product type rule has one pivot.
	 * @see is_eigen_scalar
	 */
	template <typename... Pivots>
	struct supports;

	/**
	 * @brief The product Eigen prepares for the cores of three operands.
	 *
	 * @tparam T The element type of the three operands.
	 */
	template <typename T>
	using product_type = eigen_gemm_product<T>;
};

template <typename Pivot>
struct eigen_gemm::supports<Pivot>
	: is_eigen_scalar<Pivot>
{
};

} // namespace cpu
} // namespace rexlib
