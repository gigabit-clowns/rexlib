// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>

namespace rexlib
{

class execution_context;

/**
 * @brief Test element-wise whether the sign bit of an array is set.
 *
 * @param x The array to be tested.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise test.
 *
 * @note Only floating point arrays are accepted. This distinguishes
 * negative zero from positive zero; for integers, comparing
 * against zero says the same thing more plainly.
 */
REXLIB_API
array sign_bit(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compose an array from the magnitude of one and the sign of another.
 *
 * @param x The array supplying the magnitude.
 * @param y The array supplying the sign.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise composition.
 */
REXLIB_API
array copysign(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out = nullptr
);

} // namespace rexlib
