// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Get the greatest distance two softmaxes of the same element of a
 * line may be apart.
 *
 * Both sides reduce the line as `logsumexp` does (see
 * @ref measure_logsumexp_distance), to its largest element `M` in the
 * compute type `c` and the divisor `L = Σ exp(x − M)`, summed in double and
 * converted to `c` unless that is double. They then compute
 * `exp(x − M) / L` in `c`. The result `r` reaches either side with a
 * relative error of at most `(1 + a)·(1 + 2·k_c·u_c)·(1 + u_c) /
 * ((1 − δ)·(1 − v)) − 1`, where:
 *
 * - `a = exp(u_c·(M − x)) − 1` comes from the difference `x − M`, rounded
 *   in `c`, that the exponential is taken of;
 * - `2·k_c·u_c` comes from that exponential, of `k_c` ULPs;
 * - `u_c` comes from the division;
 * - `δ` is the relative error of the sum (@ref measure_logsumexp_sum_error);
 * - `v` is `u_c` for the conversion of the divisor, or 0 in double.
 *
 * Among subnormal values of `c`, where the error is absolute, the
 * exponential is within `k_c` of their spacing and the quotient within
 * half of it. The two results are within
 * twice that, plus the rounding of each to the storage type.
 *
 * - An element of a line with a NaN, with +inf, or with no finite element
 *   is a NaN on both sides: exact.
 * - An element that is -inf is 0 on both sides: exact.
 * - The largest element of a line with no other finite element is 1 on
 *   both sides: exact.
 *
 * @param type The element type, real floating point.
 * @param line The line of the element.
 * @param value The element.
 * @return double The distance.
 */
double measure_softmax_distance(
	numerical_type type,
	const logsumexp_line &line,
	double value
);

/**
 * @brief Make the tolerance of a softmax along some axes.
 *
 * @param type The element type of the input and of the output.
 * @param axes The axes the softmax is taken along.
 * @return tolerance The distance of each element, as
 * @ref measure_softmax_distance gives it from the element and the line of
 * the input it belongs to.
 */
tolerance make_softmax_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
