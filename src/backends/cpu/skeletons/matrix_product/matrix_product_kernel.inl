// SPDX-License-Identifier: GPL-3.0-only

#include "matrix_product_kernel.hpp"

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename Product>
inline
matrix_product_kernel<Product>::matrix_product_kernel(
	const operand_core &out_core,
	const operand_core &left_core,
	const operand_core &right_core,
	matrix_product_conjugation conjugation
)
	: m_product(out_core, left_core, right_core, conjugation)
	, m_cost(
		std::max<std::size_t>(
			left_core.get_extent(0) *
			left_core.get_extent(1) *
			right_core.get_extent(1),
			1
		)
	)
{
}

template <typename Product>
template <typename T>
inline
void matrix_product_kernel<Product>::operator()(
	const batched_core_layout_plan& /*plan*/,
	const loop_schedule& /*inner*/,
	T *out,
	const T *left,
	const T *right
) const
{
	m_product(out, left, right);
}

template <typename Product>
inline
std::size_t matrix_product_kernel<Product>::get_element_cost() const noexcept
{
	return m_cost;
}

template <typename Product>
inline
std::size_t matrix_product_kernel<Product>::get_inner_count() const noexcept
{
	return 0;
}

} // namespace cpu
} // namespace rexlib
