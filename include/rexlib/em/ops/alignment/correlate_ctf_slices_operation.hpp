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
	correlate_ctf_slices,
	em_component,
	REXLIB_OPERANDS("cross", "power"),
	REXLIB_OPERANDS(
		"cross",
		"power",
		"image",
		"volume",
		"transform",
		"shift",
		"ctf",
		"weight",
		"radial_weight"
	),
	ctf_slice_correlation_shape_rule,
	ctf_slice_correlation_type_rule
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, seen
 * through their contrast transfer function, shell by shell.
 *
 * The hypotheses are those of match_ctf_slices_likelihood_operation: an
 * image, a volume, a transform, a shift and the parameters of a CTF. For
 * every frequency shell the operation adds two sums of each hypothesis,
 * times its weight, to two accumulators: the product of the image and its
 * projection, and the power of the projection. They are the terms of the
 * score of match_ctf_slices_likelihood_operation before it adds the shells
 * up.
 *
 * @par Operands
 * - `cross`, `power`: a value per frequency shell, with the core axis
 *   (n / 2 + 1). They are the accumulators, and they have the same batch
 *   axes.
 * - `image`, `volume`, `transform`, `shift`, `ctf`: as
 *   match_ctf_slices_likelihood_operation takes them.
 * - `weight`: a weight per hypothesis, without core axes.
 * - `radial_weight`: a weight per frequency shell, with the core axis
 *   (n / 2 + 1).
 * - the outputs `cross` and `power`: the accumulators plus the sums.
 *
 * Passing the accumulators as the outputs updates them in place. Any other
 * overlap between an output and an input gives unspecified values.
 *
 * @par Batches
 * The batch axes of all inputs broadcast together, and each output has
 * the shape of its accumulator. The sums along a broadcast axis that the
 * accumulators lack, or hold with an extent of 1, are added up. For
 * example, accumulators of batch (I, 1, 1) with images of batch
 * (I, 1, 1), transforms of batch (R, 1), shifts of batch (T) and weights
 * of batch (I, R, T) give every image the sums over its R transforms and
 * T shifts. Accumulators without batch axes add up every hypothesis.
 *
 * @par Sums
 * Let S, c, X, m and P = c S be those of
 * match_ctf_slices_likelihood_operation for a hypothesis, w its weight and r
 * the radial weight of the shell s. Over the elements k of the half spectrum
 * of the image whose shell is s:
 * - cross[s] += w r sum over k of m(k) Re(conj(P[k]) X[k])
 * - power[s] += w r sum over k of m(k) |P[k]|^2
 *
 * The elements, their shells and their multiplicity m are the scored
 * frequencies of match_ctf_slices_likelihood_operation. So with a weight of
 * 1 the score that operation adds is the sum over the shells of
 * 2 cross[s] - power[s].
 *
 * The quotient cross[s] / power[s] is the scale that brings the
 * projections closest to the images in a shell. With Q[s] the sum over
 * the same elements of m r |X[k]|^2, the squared difference between the
 * images and the projections in a shell, weighted, is
 * Q[s] sum of w - 2 cross[s] + power[s].
 *
 * The image is not read at the shells after the last one whose radial
 * weight is not 0.
 *
 * @par Weight precision
 * The operation names a weight_precision, exact by default. With coarse and
 * the linear window, the slice S of a hypothesis may differ from the one
 * match_ctf_slices_likelihood_operation names, within the bound it states:
 * an element of P = c S by up to |c| 2^-6 times the sum of |V(g)| over the 8
 * voxels around its sample. The sums differ as such a P makes them: with dP
 * the difference of an element, its term of cross changes by w r m |dP| |X|
 * at most, and its term of power by w r m (2 |P| |dP| + |dP|^2). Which
 * weights are used is the backend's and the device's: such results need not
 * agree between backends, devices or driver versions. Every other window,
 * and exact, weigh each voxel by kappa(g - K).
 *
 * @par Skipped hypotheses
 * A hypothesis whose weight is 0 adds nothing, whatever the other
 * operands hold.
 *
 * @see correlate_slices_operation
 * @see correlate_weighted_slices_operation
 * @see match_ctf_slices_likelihood_operation
 * @see extract_slices_operation
 * @see ctf_2d_operation
 * @see ctf_optics
 * @see gridding_window
 * @see weight_precision
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API correlate_ctf_slices_operation final
	: public trivial_operation<
		correlate_ctf_slices_operation,
		correlate_ctf_slices_operation_traits
	>
{
public:
	/**
	 * @brief Construct a correlation through the CTF.
	 *
	 * @param window The window that weighs the voxels around a sample.
	 * @param optics The optics of the microscope.
	 * @param pixel_size The size of a pixel of the images, in angstroms.
	 * @param precision How exactly the window weighs the voxels.
	 *
	 * @throws std::invalid_argument When the pixel size is not finite and
	 * positive.
	 */
	correlate_ctf_slices_operation(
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
