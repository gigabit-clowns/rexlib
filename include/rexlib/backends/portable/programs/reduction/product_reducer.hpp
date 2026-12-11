// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "arithmetic_reducer.hpp"

#include "../../annotations.hpp"

namespace rexlib
{
namespace portable
{

/**
 * @brief The arithmetic of @ref product_reducer, which multiplies two
 * values.
 */
struct product_arithmetic
{
	/**
	 * @brief Fold two values.
	 *
	 * @tparam T The type of the values.
	 * @param x The first value.
	 * @param y The second value.
	 * @return T Their product, as @ref product_of computes it.
	 */
	template <typename T>
	REXLIB_PORTABLE_FUNCTION
	static T combine(T x, T y) noexcept;

	/**
	 * @brief Get the value that leaves any value unchanged.
	 *
	 * @return int One.
	 */
	REXLIB_PORTABLE_FUNCTION
	static int neutral() noexcept;
};

/**
 * @brief The product of the elements folded into one output element.
 *
 * Computes what the `product` operation computes for each output element.
 * A reducer as @ref sum_reducer describes them, whose members are those
 * of @ref arithmetic_reducer over multiplication.
 */
struct product_reducer : arithmetic_reducer<product_arithmetic>
{
};

} // namespace portable
} // namespace rexlib

#include "product_reducer.inl"
