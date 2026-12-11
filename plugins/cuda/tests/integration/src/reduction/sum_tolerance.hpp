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
 * @brief Get the greatest distance two sums of the same line may be apart.
 *
 * Both sides fold the line in an order of their own, accumulating in the
 * compute type of the element type: float for float16 and float32, double
 * for float64, and each part on its own for a complex type. A fold of `n`
 * terms in any order is within `γ(n−1)·M` of the exact sum, where `M` is
 * the sum of the moduli of the terms, `γ(k) = k·u / (1 − k·u)` and `u` is
 * the unit roundoff of the accumulator; so two folds are within twice
 * that. A float16 sum is then rounded once more on each side: each moves
 * by at most an epsilon of half precision of twice its modulus, or half
 * its smallest subnormal.
 *
 * The distance is 0, an exact comparison, where both sides compute the
 * same: a line of at most two elements, folded by one correctly rounded
 * addition at most, and a line of whole numbers whose magnitude the
 * accumulator holds exactly, every partial sum then being a whole number
 * no larger than it. It is infinite where the order decides whether the
 * sum overflows: the magnitude reaches the largest finite accumulator, or
 * a float16 sum may round either way across the largest finite half.
 *
 * A part that is a NaN or an infinity on either side compares as within 0
 * units in the last place, whatever the distance: with no overflow, which
 * the infinite distance stands for, every order of a line with a NaN or an
 * infinity gives the same one.
 *
 * @param type The element type, floating point or complex.
 * @param line The line.
 * @return double The distance, which bounds each part.
 */
double measure_sum_distance(numerical_type type, const reduction_line &line);

/**
 * @brief Make the tolerance of a sum along some axes.
 *
 * @param type The element type of the input and of the output.
 * @param axes The axes reduced.
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose sums wrap and are therefore exact in any order; otherwise
 * the distance of each element, as @ref measure_sum_distance gives it from
 * the line of the input it folds.
 */
tolerance make_sum_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

/**
 * @brief Get the greatest distance two means of the same line may be
 * apart.
 *
 * A mean accumulates in the compute type of its output, the inexact
 * counterpart of the input's type: double for an integer input, each
 * integer converting to the same double on both sides. Each side's sum is
 * within the error `e` of a fold, as @ref measure_sum_distance describes
 * it, of the exact sum `S`, and dividing it by `n` moves it by at most the
 * unit roundoff `u` of the quotient, so two means are within
 * `2·(e/n + u·(|S| + e)/n)`. A float16 mean then rounds to half precision
 * on each side, within the range of the values it averages.
 *
 * The distance is 0 where both sides compute the same: a line of at most
 * two elements, one addition and one division each correctly rounded, of
 * no elements, a NaN on both, and a line whose sum is exact, as for
 * @ref measure_sum_distance, divided the same way on both sides. It is
 * infinite where the order decides whether the sum overflows.
 *
 * @param type The element type of the input.
 * @param line The line.
 * @return double The distance, which bounds each part.
 */
double measure_mean_distance(numerical_type type, const reduction_line &line);

/**
 * @brief Make the tolerance of a mean along some axes.
 *
 * @param type The element type of the input.
 * @param axes The axes reduced.
 * @return tolerance The distance of each element, as
 * @ref measure_mean_distance gives it from the line of the input it folds.
 */
tolerance make_mean_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
