// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Add an element to a partial sum of half precision values as the
 * CPU adds it: in single precision, then rounded to half precision.
 *
 * @param sum The partial sum, a half precision value.
 * @param value The element, a half precision value.
 * @return double The new partial sum, a half precision value.
 */
double add_in_half(double sum, double value) noexcept;

/**
 * @brief Get the greatest distance two cumulative sums may be apart at an
 * element.
 *
 * Element `k` of a line adds the `n = k + 1` terms up to it. Each side
 * computes it as a tree of merges over exactly those terms, with no
 * identity merged in, accumulating in the compute type of the element
 * type: so each is within `γ(n−1)·M` of the exact sum, where `M` is the sum
 * of the moduli of the terms, and two sides are within twice that, as for
 * @ref measure_sum_distance applied to the prefix.
 *
 * A float16 element differs: the CPU stores every partial sum, rounding it
 * to half precision, so its own bound grows with the half precision unit
 * roundoff and soon means nothing. Its distance from the exact sum is
 * measured instead, from @p sequential, the result of its order, which
 * @ref add_in_half repeats. The other side accumulates in single
 * precision and is within `γ(n−1)·M` of the exact sum before one rounding
 * to half precision. The distance is the sum of the two, and of the
 * rounding of the exact sum in double.
 *
 * The distance is 0 where both sides compute the same: an element of at
 * most two terms, one correctly rounded addition and one store, and a
 * prefix of whole numbers whose magnitude every partial sum holds exactly,
 * the accumulator for most types and half precision for float16. It is
 * infinite where the order decides whether the sum overflows, including a
 * float16 prefix whose partial sums overflow in the CPU's order.
 *
 * @param type The element type, floating point or complex.
 * @param prefix The line of the terms up to the element.
 * @param sequential For float16 and complex float16, each part of the
 * CPU's result, the sum of the finite components in order through
 * @ref add_in_half; otherwise unused.
 * @return double The distance, which bounds each part.
 */
double measure_cumulative_sum_distance(
	numerical_type type,
	const reduction_line &prefix,
	const std::array<double, 2> &sequential
);

/**
 * @brief Make the tolerance of a cumulative sum along an axis.
 *
 * @param type The element type of the input and of the output.
 * @param axes The axis scanned, alone.
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose sums wrap and are therefore exact in any order; otherwise
 * the distance of each element, as @ref measure_cumulative_sum_distance
 * gives it from the terms up to it along the axis.
 * @throws std::invalid_argument If @p axes does not hold one axis.
 */
tolerance make_cumulative_sum_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
