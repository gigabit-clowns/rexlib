// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_matrix_product.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Gemm>
template <typename Op, typename T>
inline
matrix_product_kernel<typename Gemm::template product_type<T>>
matrix_matrix_product<Gemm>::operator()(
	const Op& /*operation*/,
	type_list<T> /*output_types*/,
	type_list<T, T> /*input_types*/,
	const batched_core_layout_plan &plan
) const
{
	using kernel_type =
		matrix_product_kernel<typename Gemm::template product_type<T>>;

	return kernel_type(
		plan.get_output_core(0),
		plan.get_input_core(0),
		plan.get_input_core(1),
		matrix_product_conjugation::none
	);
}

} // namespace cpu
} // namespace rexlib
