// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Work out how far each element of an insertion of slices may lie
 * from the CPU's.
 *
 * An element of the numerator holds A + sum_j p_j kappa_j w_j r_j v_j over
 * its Q terms: a tap of a sample of an image under a shift, the halves k
 * and -k counted apart. K has the same bits on both sides, so both sides
 * have the same terms, whatever the order they add them in. Any order
 * rounds a sum of Q + 1 values within Q eps of the sum of their moduli, so
 * the distance is (2 Q + c) eps (|A| + sum_j kappa_j |w_j r_j| |X_j|): the
 * sums of both sides, and c for the rounding of each term on both sides.
 * The moduli are bounded by the sums of the moduli of the parts, which do
 * not overflow where the parts are finite.
 *
 * The two sides form the products of a term in different orders, and sum
 * the shift weights apart or not, so where a value either side forms may
 * overflow they may overflow apart. Every product and partial sum either
 * side forms at a voxel is below
 * 8 (|A| + sum_j max(1, |w_j|) max(1, |r_j|) max(1, |X_j|)), the 8 for
 * the two products of a complex product, the moduli of the parts and the
 * roundings, since a window weight and a translation are at most 1. Where
 * that reaches the greatest finite value of the real type, the distance is
 * infinite. The denominator is the same without |X_j|, and D for A.
 * A term holds three window weights (each within two roundings, and two
 * products), the translation of its image (5 eps a factor, counted as for
 * extraction: the device's, and the CPU's own in complex128), the phase of
 * the volume, and four products, so c = 64 covers it. The denominator is
 * the same with |w_j r_j| in place of |w_j r_j| |X_j| and D for A. eps is
 * the machine epsilon of the real type.
 *
 * The terms are those the CPU scatters: every inserted sample of every
 * slice, image and shift whose weight is not 0, placed with K computed in
 * the real type as the CPU computes it, on the voxels the accumulators
 * store: g_x >= 0, and -N / 2. A tap of weight 0 adds nothing to the bound
 * but its count, unless its sample is not finite.
 *
 * @param inputs The inputs of the insertion, as the operation takes them.
 * @param window The window.
 * @param output The output: 0, the numerator, or 1, the denominator.
 * @return std::vector<double> One distance per element of the output, in
 * row-major order.
 */
std::vector<double> measure_slice_insertion_distances(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	std::size_t output
);

/**
 * @brief Make the tolerance of an output of an insertion of slices.
 *
 * @param window The window.
 * @param output The output: 0, the numerator, or 1, the denominator.
 * @return tolerance The distances of @ref measure_slice_insertion_distances,
 * with the special values unspecified.
 */
tolerance make_slice_insertion_tolerance(
	const em::gridding_window &window,
	std::size_t output
);

} // namespace cuda
} // namespace rexlib
