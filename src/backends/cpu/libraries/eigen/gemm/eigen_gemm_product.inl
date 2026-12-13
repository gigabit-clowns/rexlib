// SPDX-License-Identifier: GPL-3.0-only

#include "eigen_gemm_product.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
eigen_gemm_product<T>::eigen_gemm_product(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core,
	matrix_product_conjugation conjugation
)
	: m_out_core(out_core)
	, m_left_core(left_core)
	, m_right_core(right_core)
	, m_function(
		resolve_eigen_gemm<scalar_type>(
			out_core,
			left_core,
			right_core,
			conjugation
		)
	)
{
}

template <typename T>
inline
void eigen_gemm_product<T>::operator()(
	T *out,
	const T *left,
	const T *right
) const
{
	m_function(
		reinterpret_cast<scalar_type*>(out),
		reinterpret_cast<const scalar_type*>(left),
		reinterpret_cast<const scalar_type*>(right),
		m_out_core,
		m_left_core,
		m_right_core
	);
}

} // namespace cpu
} // namespace rexlib
