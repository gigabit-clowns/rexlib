// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/alignment/slice_matching_rules.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

namespace rexlib
{
namespace em
{

REXLIB_DECLARE_OPERATION_TRAITS(
	match_ctf_slices_likelihood,
	em_component,
	REXLIB_OPERANDS("log_posterior"),
	REXLIB_OPERANDS(
		"log_prior",
		"image",
		"volume",
		"transform",
		"shift",
		"ctf",
		"radial_weight"
	),
	ctf_slice_matching_shape_rule,
	ctf_slice_matching_type_rule
);

/**
 * @brief Score images against the slices of the spectra of volumes, seen
 * through their contrast transfer function.
 *
 * An image, a volume, a transform, a shift and the parameters of a CTF
 * make a hypothesis: the image is the projection of the volume that the
 * transform and the shift give, seen through the CTF. The operation adds
 * the score of every hypothesis to a prior. The score grows as the image
 * and the projection agree.
 *
 * @par Operands
 * - `log_prior`: a value per hypothesis, without core axes. It is the
 *   accumulator.
 * - `image`: half spectra of square images, with the core axes
 *   (n, n / 2 + 1), as rfft2 returns them.
 * - `volume`: half spectra of cubic volumes, with the core axes
 *   (N, N, N / 2 + 1), as rfftn returns them.
 * - `transform`: 3x4 matrices [A | t], as extract_slices_operation takes
 *   them.
 * - `shift`: translations (x, y) in pixels, with the core axis (2). A shift
 *   is added to the first two elements of t.
 * - `ctf`: the four CTF parameters, with the core axis (4), as
 *   ctf_2d_operation takes them.
 * - `radial_weight`: a weight per frequency shell, with the core axis
 *   (n / 2 + 1).
 * - `log_posterior`: the prior plus the scores.
 *
 * Passing the accumulator as the output updates it in place. Any other
 * overlap between the output and an input gives unspecified values.
 *
 * @par Batches
 * The batch axes of all inputs broadcast together, and the output has the
 * shape of `log_prior`. The scores along a broadcast axis that `log_prior`
 * lacks, or holds with an extent of 1, are summed. For example, a prior of
 * batch (I, R, T) with images of batch (I, 1, 1), transforms of batch
 * (R, 1) and shifts of batch (T) scores every image against every
 * transform and shift. A prior of batch (I, 1, R, T) with images and
 * transforms of batch (I, F, 1, 1) and (I, F, R, 1) sums the scores of the
 * F images of each hypothesis.
 *
 * @par Score
 * Let S be the slice extract_slices_operation extracts from the volume for
 * the transform [A | t + s], where s is the shift, with the window of this
 * operation and a radial weight of 1. Let c be the CTF ctf_2d_operation
 * evaluates for the parameters, with the optics and the pixel size of this
 * operation. With X the image, r the radial weight of the shell of the
 * frequency k, and P = c S:
 * - score = sum over k of m(k) r (2 Re(conj(P[k]) X[k]) - |P[k]|^2)
 * - log_posterior = log_prior + the sum of the scores reduced into it
 *
 * The sum runs over the elements of the half spectrum of the image. m is
 * the multiplicity of an element: 2 when it also stands for its opposite
 * frequency, and 1 when its x frequency is 0. So the score is a sum over
 * the full spectrum. It is -sum of m r |P - X|^2 without its term
 * sum of m r |X|^2, which depends on the image and the radial weight alone.
 *
 * With r = 1 / (2 v), where v is the mean of |noise[k]|^2 over a shell, the
 * score is the logarithm of the likelihood of the image under Gaussian
 * noise, up to a term that is the same for every volume, transform, shift
 * and CTF.
 *
 * @par Scored frequencies
 * An element of the image adds nothing when extract_slices_operation
 * would not extract its frequency:
 * - its shell, |k| rounded to the nearest integer with halves up, exceeds
 *   n / 2 rounded down;
 * - n is even and its x or y frequency is n / 2 or -n / 2;
 * - the radial weight of its shell is 0.
 *
 * The image is not read at the shells after the last one whose radial
 * weight is not 0.
 *
 * @par Weight precision
 * The operation names a weight_precision, exact by default. With coarse and
 * the linear window, the slice S of a hypothesis may differ from the one
 * above as extract_slices_operation allows, with a radial weight of 1: each
 * element of S by up to 2^-6 times the sum of |V(g)| over the 8 voxels
 * around its sample. So an element of P = c S may differ by up to
 * |c| 2^-6 times that sum, and the score by what such a P gives: with dP
 * the difference of an element, its term changes by
 * m r (2 Re(conj(dP) (X - P)) - |dP|^2), which is at most
 * m r (2 |dP| |X - P| + |dP|^2) in magnitude. Which weights are used is
 * the backend's and the device's: such results need not agree between
 * backends, devices or driver versions. Every other window, and exact,
 * weigh each voxel by kappa(g - K).
 *
 * @par Masked hypotheses
 * An element of `log_prior` that is negative infinity is not scored: its
 * output is negative infinity, whatever the other operands hold.
 *
 * @see match_slices_likelihood_operation
 * @see match_weighted_slices_likelihood_operation
 * @see extract_slices_operation
 * @see ctf_2d_operation
 * @see ctf_optics
 * @see gridding_window
 * @see weight_precision
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API match_ctf_slices_likelihood_operation final
	: public trivial_operation<
		match_ctf_slices_likelihood_operation,
		match_ctf_slices_likelihood_operation_traits
	>
{
public:
	/**
	 * @brief Construct a matching through the CTF.
	 *
	 * @param window The window that weighs the voxels around a sample.
	 * @param optics The optics of the microscope.
	 * @param pixel_size The size of a pixel of the images, in angstroms.
	 * @param precision How exactly the window weighs the voxels.
	 *
	 * @throws std::invalid_argument When the pixel size is not finite and
	 * positive.
	 */
	match_ctf_slices_likelihood_operation(
		const gridding_window &window,
		const ctf_optics &optics,
		double pixel_size,
		weight_precision precision = weight_precision::exact
	);

	/**
	 * @brief Get the gridding window.
	 *
	 * @return const gridding_window& The window.
	 */
	const gridding_window& get_window() const noexcept;

	/**
	 * @brief Get the optics of the microscope.
	 *
	 * @return const ctf_optics& The optics.
	 */
	const ctf_optics& get_optics() const noexcept;

	/**
	 * @brief Get the size of a pixel of the images.
	 *
	 * @return double The size, in angstroms.
	 */
	double get_pixel_size() const noexcept;

	/**
	 * @brief Get how exactly the window weighs the voxels.
	 *
	 * @return weight_precision The precision.
	 */
	weight_precision get_weight_precision() const noexcept;

private:
	gridding_window m_window;
	ctf_optics m_optics;
	double m_pixel_size;
	weight_precision m_weight_precision;
};
REXLIB_END_TEMPLATE_BASE

} // namespace em
} // namespace rexlib
