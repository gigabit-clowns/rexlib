// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/numerical/fixed_width_float.hpp>

#include <complex>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Whether Eigen computes with an element type as its scalar.
 *
 * Eigen has no numeric traits for float16_t nor for its complex
 * counterpart. Every other arithmetic element type is a scalar Eigen knows:
 * the fixed-width integers, float, double and their complex counterparts.
 *
 * @tparam T The element type.
 */
template <typename T>
struct is_eigen_scalar
	: std::integral_constant<
		bool,
		!std::is_same<T, float16_t>::value &&
		!std::is_same<T, std::complex<float16_t>>::value
	>
{
};

} // namespace cpu
} // namespace rexlib
