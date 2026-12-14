// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Whether the matrix products compute an element type: every one
 * their type rule admits but float16 and complex float16, which the CPU
 * does not multiply either.
 *
 * @tparam Pivots The element type the type rule resolves its pivot to.
 */
template <typename... Pivots>
struct matrix_product_support;

template <typename Pivot>
struct matrix_product_support<Pivot>
	: std::integral_constant<
		bool,
		!std::is_same<Pivot, float16_t>::value &&
			!std::is_same<Pivot, std::complex<float16_t>>::value
	>
{
};

} // namespace cuda
} // namespace rexlib
