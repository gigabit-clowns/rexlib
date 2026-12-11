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
 * @brief Get the greatest distance two products of the same line may be
 * apart.
 *
 * Both sides multiply the line in an order of their own, accumulating in
 * the compute type of the element type: float for float16 and float32,
 * double for float64, and a complex of those for a complex type. While no
 * partial product overflows or underflows, a product of `n` real factors
 * in any order is within `γ(n−1)·|P|` of the exact product `P`, so two
 * are within twice that. A complex multiplication is within `√5·u` of the
 * exact one in modulus, with or without a fused multiply-add, so a complex
 * product is within `((1 + √5·u)^(n−1) − 1)·|P|` in modulus, which bounds
 * each part; a part may also underflow while the modulus does not, which
 * adds at most the smallest subnormal per multiplication, grown by the
 * factors after it. A float16 product then rounds to half precision on
 * each side.
 *
 * A partial product in any order lies between the product of the moduli
 * below one and the product of those above one, so the distance is
 * infinite unless both, grown by the rounding, stay in the normal range of
 * the accumulator. Within it:
 *
 * - a real line with a zero or a non-finite element is exact, its product
 *   being a signed zero, an infinity or a NaN in any order;
 * - a real line of at most two elements is exact, one correctly rounded
 *   multiplication at most, and so is any line of at most one element.
 *
 * @param type The element type, floating point or complex.
 * @param line The line.
 * @return double The distance, which bounds each part.
 */
double measure_product_distance(numerical_type type, const product_line &line);

/**
 * @brief Make the tolerance of a product along some axes.
 *
 * @param type The element type of the input and of the output.
 * @param axes The axes reduced.
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose products wrap and are therefore exact in any order;
 * otherwise the distance of each element, as
 * @ref measure_product_distance gives it from the line of the input it
 * folds.
 */
tolerance make_product_tolerance(
	numerical_type type,
	std::vector<std::size_t> axes
);

} // namespace cuda
} // namespace rexlib
