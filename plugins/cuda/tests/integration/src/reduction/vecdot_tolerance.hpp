// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "reduction_lines.hpp"

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Get the greatest distance two contractions of the same line may
 * be apart.
 *
 * Both sides add the products of the line in an order of their own, in
 * the compute type of the element type, each part of a complex type on its
 * own. The terms of a part are the exact products of
 * @ref measure_vecdot_lines and `M` the sum of their moduli. nvcc may
 * contract a product into the addition that takes it, where the CPU rounds
 * the product and then the sum, and the CPU's order differs. As built, the
 * device fuses one of the two products of each part of a complex product
 * into the other's addition, `fma(a, c, b·d)`, and the addition into the
 * accumulator takes the result of that FMA, not a product, so it stays
 * apart; a real fold is not fused, since the product is shared by the
 * `lift` of a row's first pair and by the `accumulate` of the others. The
 * bound does not rest on either: another nvcc or another tile may fuse
 * otherwise.
 *
 * A fused step is still one rounding, of the form `(s + t)(1 + δ)`: fusing
 * removes the rounding of the product and adds none. So whatever nvcc
 * fuses, and in any order, each term reaches the result through at most
 * `k` roundings, and each side is within `γ(k)·M` of the exact sum
 * (Higham, Lemma 3.1), where `γ(k) = k·u / (1 − k·u)` and `u` is the unit
 * roundoff of the accumulator, for a line of `n` pairs:
 *
 * - float32 and float64: `k = n`, the rounding of the product, fused away
 *   or not, and at most `n − 1` additions on the path of a term through any
 *   tree of additions;
 * - complex float32 and float64: `k = n + 1`, the rounding of a product and
 *   that of the sum of the two products of a part, then the additions;
 *   with an FMA, `(a·c + b·d·(1 + δ1))(1 + δ2)`, as many;
 * - float16: `k = n − 1`: a product of two halves holds 22 significant bits
 *   and at least 2^-48, so single precision holds it exactly, and this is a
 *   sum of exact terms;
 * - complex float16: `k = n`: the products are exact, so the sum of the two
 *   of a part rounds once, fused or not, to the same value.
 *
 * Two contractions are within twice that. A product, or an FMA, that
 * rounds into the subnormal range errs absolutely instead, by less than
 * the smallest subnormal, an addition landing there being exact: `n` such
 * roundings a side for a real type, `3·n` for a complex one (two products
 * and the sum of a part), none for the half types, each carried through
 * the later roundings. A float16 result is then rounded once more on each
 * side, as a sum is (@ref measure_sum_distance).
 *
 * The distance is 0, an exact comparison, where both sides compute the
 * same: a line of no pairs, whose contraction is zero, and a line whose
 * terms are whole numbers with a magnitude the accumulator holds exactly,
 * every product and every partial sum then being a whole number no larger.
 * It is infinite where the order or the fusion decides whether the result
 * overflows: the magnitude reaches the largest finite accumulator, a
 * float16 result may round either way across the largest finite half, or
 * a pair of finite elements overflows even in double. Unlike a sum, a line
 * of one or two pairs has no exact comparison: a complex product is fused
 * on its own, and a contraction of two real pairs may be.
 * Should the CPU fuse too, as on a host with FMA, it only removes
 * roundings, and the distance still bounds it.
 *
 * A part that is a NaN or an infinity on either side compares as within 0
 * units in the last place, as for a sum.
 *
 * @param type The element type, floating point or complex.
 * @param line The line.
 * @return double The distance, which bounds each part.
 */
double measure_vecdot_distance(
	numerical_type type,
	const reduction_line &line
);

/**
 * @brief Make the tolerance of a contraction of two arrays along one axis.
 *
 * @param type The element type of the inputs and of the output.
 * @param axis The axis contracted, of the larger rank of the two inputs.
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose products and sums wrap and are therefore exact in any
 * order; otherwise the distance of each element, as
 * @ref measure_vecdot_distance gives it from the line of the inputs it
 * folds.
 */
tolerance make_vecdot_tolerance(numerical_type type, std::size_t axis);

} // namespace cuda
} // namespace rexlib
