// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_vector_product.hpp"

#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>

namespace rexlib
{
namespace cpu
{

template <typename Gemm>
template <typename Op, typename T>
inline
matrix_product_kernel<typename Gemm::template product_type<T>>
matrix_vector_product<Gemm>::operator()(
	const Op& /*operation*/,
	type_list<T> /*output_types*/,
	type_list<T, T> /*input_types*/,
	const batched_core_layout_plan &plan
) const
{
	using kernel_type =
		matrix_product_kernel<typename Gemm::template product_type<T>>;

	return kernel_type(
		pad_as_column(get_output_core(plan, 0)),
		get_input_core(plan, 0),
		pad_as_column(get_input_core(plan, 1)),
		matrix_product_conjugation::none
	);
}

} // namespace cpu
} // namespace rexlib
