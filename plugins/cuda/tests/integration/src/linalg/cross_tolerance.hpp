// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>

#include <cstddef>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Make the tolerance of a cross product of two arrays along one
 * axis.
 *
 * Component i of a product is l[i + 1]·r[i + 2] − l[i + 2]·r[i + 1], the
 * indices modulo three: a contraction of two pairs, the second negated,
 * which a negation leaves exact. Both sides compute it as a contraction of
 * two pairs does, in the compute type of the element type, each part of a
 * complex type on its own:
 *
 * - a real component is the difference of two rounded products, which nvcc
 *   may fuse into `fma(l, r, −l'·r')`;
 * - a complex component is the difference of two complex products, each
 *   part of which is the sum of two rounded products, `ac − bd` or
 *   `ad + bc`, which nvcc may fuse in turn; the difference takes the
 *   results of those sums, not products, so it rounds on its own.
 *
 * That is the line of two pairs @ref measure_vecdot_distance bounds,
 * whatever nvcc fuses: each term reaches the result through at most `k`
 * roundings, k = 2 for float32 and float64, 3 for their complex types, 1
 * for float16, whose products single precision holds exactly, and 2 for
 * complex float16, then the rounding of a half result on each side. The
 * terms of each line are those of @ref measure_cross_lines, the exact
 * products of the components, so the bound is `2·γ(k)` of the sum of
 * their moduli per part, plus the subnormal and half terms that function
 * counts. The distance is 0 where every term is a whole number the compute
 * type holds, and infinite where the order or the fusion decides whether a
 * component overflows.
 *
 * @param type The element type of the inputs and of the output.
 * @param axis The axis of the components, of the larger rank of the two
 * inputs.
 * @return tolerance Exact for a type that is neither floating point nor
 * complex, whose products and differences wrap and are therefore exact;
 * otherwise the distance of each element, as @ref measure_vecdot_distance
 * gives it from the line of the inputs it is a product of.
 */
tolerance make_cross_tolerance(numerical_type type, std::size_t axis);

} // namespace cuda
} // namespace rexlib
