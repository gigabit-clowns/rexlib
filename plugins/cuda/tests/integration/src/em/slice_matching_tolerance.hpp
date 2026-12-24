// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Work out how far each score of match_ctf_slices_likelihood may lie
 * from the CPU's.
 *
 * A score is its score to add to plus, for each of its hypotheses, an
 * image with a slice and a shift, sum_k m r (2 Re(conj(P) X) - |P|^2)
 * over the samples k of the slice up to the last shell of the image with
 * a radial weight r other than 0, with m the multiplicity of the sample,
 * X the element of the image and P = c S, the transfer of the image times
 * the sample of the slice.
 *
 * The two sides extract S within d_S of each other, as
 * @ref measure_unweighted_slice_bounds works it out, and evaluate c
 * within d_c, as @ref ctf_distance does. Their P then lie within
 * dP = |c| d_S + d_c |S| of each other, and the term of a sample within
 * m |r| (2 dP (|X| + |P|) + dP^2).
 *
 * The rest is rounding, relative to the moduli of the terms,
 * m |r| (2 |P| |X| + |P|^2). A side rounds a term a few times: the two
 * factors of the shift (each within 5 eps of exp(2 pi i k s / n), as for
 * an extraction), their product and the products of the term, 32 eps for
 * both sides. Then it adds the terms in the real type before it adds
 * their sums in double: the CPU the n rows of a column of the half
 * spectrum, the device the samples of a part of the slice, at most the K
 * of the slice. Any order rounds a sum of q values within q eps / 2 of
 * the sum of their moduli, so the sums add (n + K) eps / 2. eps is the
 * machine epsilon of the real type.
 *
 * The sums in double of the h hypotheses of a score, on both sides, add
 * 4 h times the epsilon of double of the moduli, and the rounding of the
 * score to the real type an eps of the moduli and of the score to add
 * to.
 *
 * |S| and |P| are bounded from the moduli of the voxels a sample reads,
 * which do not cancel. A score that is not scored, whose score to add to
 * is minus infinity, has a distance of 0: both sides give minus infinity.
 * A distance that is not finite is infinite.
 *
 * @param inputs The inputs of the matching, as the operation takes them.
 * @param window The window.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param precision The precision of the weights of the window.
 * @return std::vector<double> One distance per score, in row-major order.
 */
std::vector<double> measure_slice_matching_distances(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision = em::weight_precision::exact
);

/**
 * @brief Make the tolerance of match_ctf_slices_likelihood.
 *
 * @param window The window.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param precision The precision of the weights of the window.
 * @return tolerance The distances of
 * @ref measure_slice_matching_distances. The special values are
 * specified: a score that is not scored is minus infinity on both sides.
 */
tolerance make_slice_matching_tolerance(
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision = em::weight_precision::exact
);

/**
 * @brief Work out how far each sum of correlate_ctf_slices may lie from
 * the CPU's, at each shell of an output.
 *
 * An output is its accumulator plus, for each hypothesis with a weight w
 * other than 0, w sum_k m r Re(conj(P) X) for the cross term and
 * w sum_k m r |P|^2 for the power, over the samples k of the shell, with
 * m, r, X and P those of @ref measure_slice_matching_distances. As there,
 * the P of the two sides lie within dP of each other, so that the term of
 * a sample lies within m |r| |w| dP |X| for the cross term and within
 * m |r| |w| (2 |P| dP + dP^2) for the power.
 *
 * The rest is rounding, relative to the moduli of the terms,
 * m |r| |w| |P| |X| and m |r| |w| |P|^2: 32 eps for the products of a
 * term, as for a score, and for the cross term the sum in the real type of
 * the factors of the shifts of an image with a slice that add to one
 * element, q eps / 2 for q of them, each within the modulus of its
 * weight. Both sides add the terms in double, at most one per sample of
 * the shell and hypothesis, and round the output to the real type, which
 * adds an eps of the moduli and of the accumulator.
 *
 * |S| and |P| are bounded as for a score. A distance that is not finite
 * is infinite.
 *
 * @param inputs The inputs of the correlation, as the operation takes
 * them.
 * @param output The output: 0 for the cross terms, 1 for the power.
 * @param window The window.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param precision The precision of the weights of the window.
 * @return std::vector<double> One distance per element of the output and
 * shell, in row-major order.
 */
std::vector<double> measure_slice_correlation_distances(
	span<const const_array_ref> inputs,
	std::size_t output,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision = em::weight_precision::exact
);

/**
 * @brief Make the tolerance of an output of correlate_ctf_slices.
 *
 * @param output The output: 0 for the cross terms, 1 for the power.
 * @param window The window.
 * @param optics The optics.
 * @param pixel_size The size of a pixel, in angstroms.
 * @param precision The precision of the weights of the window.
 * @return tolerance The distances of
 * @ref measure_slice_correlation_distances.
 */
tolerance make_slice_correlation_tolerance(
	std::size_t output,
	const em::gridding_window &window,
	const em::ctf_optics &optics,
	double pixel_size,
	em::weight_precision precision = em::weight_precision::exact
);

} // namespace cuda
} // namespace rexlib
