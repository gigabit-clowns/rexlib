// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>

#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Measure the distance each element of a translated half spectrum
 * may lie from its value on the other backend.
 *
 * Both backends multiply the element X of the spectrum by a factor F of
 * modulus 1, as portable::half_spectrum_translation computes it, in the
 * real type T of the shift, of unit roundoff u. Each part of a factor
 * lies from exp(-2 pi i t) within:
 * - on the device, which computes F in T: the phase t in turns within 3u
 *   (k r_hi less its whole number is exact; k r_lo, each axis's sum, and
 *   the sum of the two axes round once each, below 1 in modulus), the
 *   angle 2 pi t within 8 pi u (that error, the rounding of 2 pi to T and
 *   of the product), and the cosine and sine within 2 units in the last
 *   place of a value below 1, 4u, as the CUDA programming guide documents
 *   for cosf, sinf, cos and sin;
 * - on the CPU, which computes the factor of each axis in double
 *   precision, rounds each part to T, and multiplies the two in T: 3u for
 *   the two factors (2 sqrt 2 u of the parts rounded to T, with the error
 *   of the double precision factors, the same 8 pi + 4 units of double
 *   precision), and γ(2) for their product, each part a sum of two
 *   products of modulus at most 1 in total.
 *
 * Each part of X F is then a sum of two products, rounded within γ(2)
 * of |X_re| + |X_im| whether or not they are fused, on each side. With
 * m = |X_re| + |X_im|, the parts of the two results therefore lie within
 * m (8 pi u + 4u + 3 (u + u_d) + 3 γ(2)) (1 + 8u) of each other, and 4
 * times the smallest subnormal of T further, for the products that
 * underflow.
 *
 * The distance is infinite where X or the shift has a part that is not
 * finite, or where m may overflow T, since the order of the products then
 * decides whether the result is finite.
 *
 * @param spectrum The spectrum on the host, complex64 or complex128, with
 * the core axes (n, n / 2 + 1).
 * @param shift The shifts on the host, of the real type of the spectrum,
 * with the core axis (2).
 * @return std::vector<double> The distance of each element of the result,
 * in row-major order over the broadcast batch axes and the core.
 * @throws std::invalid_argument If the types or the extents are not those
 * of the operation.
 */
std::vector<double> measure_translation_distances(
	const_array_ref spectrum,
	const_array_ref shift
);

/**
 * @brief Make the tolerance of a translation.
 *
 * @return tolerance The distance of each element, as
 * @ref measure_translation_distances gives it from the inputs.
 */
tolerance make_translation_tolerance();

} // namespace cuda
} // namespace rexlib
