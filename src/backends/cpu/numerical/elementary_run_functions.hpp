// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "binary_elementary_function.hpp"
#include "sincos_elementary_function.hpp"
#include "unary_elementary_function.hpp"

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @defgroup cpu_elementary_run_functions Elementary functions over runs
 *
 * Elementary functions evaluated over a run of contiguous elements, in the
 * vectors of the processor.
 *
 * The result of an element depends on its arguments alone: not on where it
 * lies in the run nor on the length of the run. It may differ between
 * processors, whose instruction sets round differently.
 *
 * Within the arguments listed, a result lies within the distance listed of
 * the exact one rounded to the element type, in units in the last place. On
 * ARM the distance of `log1p`, `cos`, `sincos`, `acos` and `atanh` is one
 * more. An argument outside them, as is an infinity or a NaN, gives what the
 * C library gives for it, and so does a zero or a subnormal number.
 *
 * | Function                 | Distance | Arguments, float and double     |
 * |--------------------------|----------|---------------------------------|
 * | `exp`                    | 1        | Up to 104 and up to 706         |
 * | `exp2`                   | 2        | Up to 128 and up to 1024        |
 * | `expm1`                  | 4        | Up to 104 and up to 706         |
 * | `log`                    | 4        | Positive                        |
 * | `log2`, `log10`, `log1p` | 2        | Positive                        |
 * | `sin`, `cos`, `sincos`   | 3        | Up to 39000 in magnitude        |
 * | `sinh`                   | 4        | Up to 88.7228 and 709 likewise  |
 * | `tanh`                   | 4        | Every finite one                |
 * | `asin`, `acos`           | 2        | Up to 1 in magnitude            |
 * | `atan`, `asinh`          | 3        | Every finite one                |
 * | `acosh`                  | 3        | From 1                          |
 * | `atanh`                  | 3        | Below 1 in magnitude            |
 * | `atan2`                  | 3        | Every finite pair               |
 * | `hypot`                  | 4        | Every finite pair               |
 *
 * @{
 */

/**
 * @brief Evaluates a function of one argument over a run.
 *
 * Invoked as `function(results, arguments, count)`. The results may be the
 * arguments.
 *
 * @tparam T The element type.
 */
template <typename T>
using unary_run_function =
	void (*)(T *results, const T *arguments, std::size_t count);

/**
 * @brief Evaluates a function of two arguments over a run.
 *
 * Invoked as `function(results, first, second, count)`. The results may be
 * either of the arguments.
 *
 * @tparam T The element type.
 */
template <typename T>
using binary_run_function = void (*)(
	T *results,
	const T *first,
	const T *second,
	std::size_t count
);

/**
 * @brief Evaluates the sine and the cosine over a run.
 *
 * Invoked as `function(sines, cosines, arguments, count)`. Either result may
 * be the arguments.
 *
 * @tparam T The element type.
 */
template <typename T>
using sincos_run_function = void (*)(
	T *sines,
	T *cosines,
	const T *arguments,
	std::size_t count
);

/**
 * @brief Get the function that evaluates a function of one argument in the
 * widest vectors of this processor.
 *
 * @tparam T The element type, float or double.
 * @param function The function to evaluate.
 * @return unary_run_function<T> The function over a run.
 */
template <typename T>
unary_run_function<T> resolve_run_function(unary_elementary_function function);

/**
 * @brief Get the function that evaluates a function of two arguments in the
 * widest vectors of this processor.
 *
 * @tparam T The element type, float or double.
 * @param function The function to evaluate.
 * @return binary_run_function<T> The function over a run.
 */
template <typename T>
binary_run_function<T> resolve_run_function(
	binary_elementary_function function
);

/**
 * @brief Get the function that evaluates the sine and the cosine in the
 * widest vectors of this processor.
 *
 * Its results are those of the functions of @ref unary_elementary_function,
 * bit for bit.
 *
 * @tparam T The element type, float or double.
 * @param function The function to evaluate.
 * @return sincos_run_function<T> The function over a run.
 */
template <typename T>
sincos_run_function<T> resolve_run_function(
	sincos_elementary_function function
);

/** @} */

} // namespace cpu
} // namespace rexlib
