// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>

namespace rexlib
{

class execution_context;

/**
 * @brief Raise the elements of an array to the power of another.
 *
 * The inputs must be broadcast-compatible and share the same numerical
 * type. When @p out is null, the shape and type of the result are deduced
 * from the (broadcast) inputs.
 *
 * @param x The base array.
 * @param y The exponent array.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise power x ** y.
 *
 * @note The power of integers wraps to their type. With a negative exponent
 * it is truncated towards zero, so it is zero unless the base is one or
 * minus one.
 */
REXLIB_API
array power(
	const_array_ref x,
	const_array_ref y,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise square of an array.
 *
 * @param x The array whose square is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise square.
 */
REXLIB_API
array square(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise squared modulus of an array.
 *
 * For complex types, the output is the real equivalent of the input type
 * (e.g. complex_float32 -> float32).
 *
 * @param x The array whose squared modulus is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise squared modulus.
 *
 * @note The squared modulus of a complex element is the sum of the squares
 * of its parts, so it is NaN where either part is, whatever the other.
 */
REXLIB_API
array abs2(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise reciprocal of an array.
 *
 * @param x The array whose reciprocal is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise reciprocal 1 / x.
 *
 * @note Integer arrays are not accepted: the reciprocal of every integer of
 * magnitude above one is zero.
 */
REXLIB_API
array reciprocal(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise square root of an array.
 *
 * @param x The array whose square root is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise square root.
 *
 * @note The square root of a negative real is not representable in the operand
 * type and yields NaN. Cast the input to a complex type first to obtain
 * the complex branch.
 */
REXLIB_API
array sqrt(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise cube root of an array.
 *
 * @param x The array whose cube root is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise cube root.
 *
 * @note Unlike @ref sqrt this is defined for negative arrays, and accepts only
 * real floating point ones.
 */
REXLIB_API
array cbrt(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise exponential of an array.
 *
 * @param x The array whose exponential is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise exponential.
 */
REXLIB_API
array exp(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise base two exponential of an array.
 *
 * @param x The array whose exponential is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise base two exponential.
 */
REXLIB_API
array exp2(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise exponential of an array, minus one.
 *
 * @param x The array whose exponential is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise exponential minus one.
 *
 * @note Accurate for arrays close to zero, where computing the exponential and
 * subtracting one loses the significant digits.
 */
REXLIB_API
array expm1(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise natural logarithm of an array.
 *
 * @param x The array whose logarithm is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise natural logarithm.
 */
REXLIB_API
array log(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise base two logarithm of an array.
 *
 * @param x The array whose logarithm is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise base two logarithm.
 */
REXLIB_API
array log2(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise base ten logarithm of an array.
 *
 * @param x The array whose logarithm is computed.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise base ten logarithm.
 */
REXLIB_API
array log10(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Compute the element-wise natural logarithm of one plus an array.
 *
 * @param x The array to which one is added.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The array holding the element-wise logarithm of one plus x.
 *
 * @note Accurate for arrays close to zero, where adding one first loses the
 * significant digits.
 */
REXLIB_API
array log1p(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Divide the exponential of each element of an array by the sum of
 * the exponentials along the given axes.
 *
 * @param x The array of scores.
 * @param axes The axes the sum is taken over. Negative values refer to axes
 * from the end.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used. It may be x.
 * @return array The array holding the quotients. Along the given axes they
 * add up to one.
 *
 * @note The exponentials are taken relative to the largest element along
 * the axes, so they do not overflow. Where the elements along the axes hold
 * +inf or a NaN, or are all -inf, every result along them is NaN.
 */
REXLIB_API
array softmax(
	const_array_ref x,
	span<const std::ptrdiff_t> axes,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Divide the exponential of each element of an array by the sum of
 * the exponentials of all of them.
 *
 * @param x The array of scores.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used. It may be x.
 * @return array The array holding the quotients. They add up to one.
 */
REXLIB_API
array softmax(
	const_array_ref x,
	const execution_context &context,
	array *out = nullptr
);

} // namespace rexlib
