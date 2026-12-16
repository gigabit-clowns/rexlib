// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../differential/tolerance.hpp"

#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace rexlib
{
namespace cuda
{

/**
 * @brief How an insertion of slices weighs its samples, as its bound sees
 * it: where its inputs are, and the weights a, in the numerator, and b, in
 * the denominator, of a sample of an image.
 */
class slice_insertion_weighting
{
public:
	/// The insertions.
	enum class kind
	{
		/// insert_slices: a = b = 1.
		unit,
		/// insert_weighted_slices: a = 1 and b = W(k), from the input 3.
		spectrum,
		/// insert_ctf_slices: a = c(k) and b = c(k)^2, from the CTF
		/// parameters of the input 5.
		ctf,
	};

	/// The weighting of insert_slices.
	static slice_insertion_weighting unit();

	/// The weighting of insert_weighted_slices.
	static slice_insertion_weighting spectrum();

	/**
	 * @brief The weighting of insert_ctf_slices.
	 *
	 * @param optics The optics of the operation.
	 * @param pixel_size The pixel size of the operation, in angstroms.
	 */
	static slice_insertion_weighting ctf(
		const em::ctf_optics &optics,
		double pixel_size
	);

	/// Get the insertion.
	kind get_kind() const noexcept;

	/// Get the number of inputs of the insertion.
	std::size_t get_input_count() const noexcept;

	/// Get the input of the transforms.
	std::size_t get_transform_index() const noexcept;

	/// Get the input of the shifts; their weights follow the input after.
	std::size_t get_shift_index() const noexcept;

	/// Get the input of the weights of the shifts.
	std::size_t get_weight_index() const noexcept;

	/// Get the input of the radial weights.
	std::size_t get_radial_index() const noexcept;

	/// Get the optics of a CTF weighting; null for the others.
	const em::ctf_optics* get_optics() const noexcept;

	/// Get the pixel size of a CTF weighting.
	double get_pixel_size() const noexcept;

private:
	/**
	 * @brief Construct a weighting.
	 *
	 * @param which The insertion.
	 * @param optics The optics of a CTF weighting; null for the others.
	 * @param pixel_size The pixel size of a CTF weighting, in angstroms.
	 */
	slice_insertion_weighting(
		kind which,
		std::shared_ptr<const em::ctf_optics> optics,
		double pixel_size
	);

	/// The insertion.
	kind m_kind;
	/// The optics of a CTF weighting.
	std::shared_ptr<const em::ctf_optics> m_optics;
	/// The pixel size of a CTF weighting.
	double m_pixel_size;
};

/**
 * @brief Work out how far each element of an insertion of slices may lie
 * from the CPU's.
 *
 * An element of the numerator holds A + sum_j p_j kappa_j w_j r_j a_j v_j
 * over its Q terms: a tap of a sample of an image under a shift, the
 * halves k and -k counted apart. K has the same bits on both sides, so
 * both sides have the same terms, whatever the order they add them in.
 * Any order rounds a sum of Q + 1 values within Q eps of the sum of their
 * moduli, so the distance is
 * (2 Q + c) eps (|A| + sum_j kappa_j |w_j r_j a_j| |X_j|): the sums of
 * both sides, and c for the rounding of each term on both sides.
 * The moduli are bounded by the sums of the moduli of the parts, which do
 * not overflow where the parts are finite.
 *
 * The two sides form the products of a term in different orders, and sum
 * the shift weights apart or not, so where a value either side forms may
 * overflow they may overflow apart. Every product and partial sum either
 * side forms at a voxel is below
 * 8 (|A| + sum_j max(1, |w_j|) max(1, |r_j|) max(1, |a_j|) max(1, |X_j|)),
 * the 8 for the two products of a complex product, the moduli of the parts
 * and the roundings, since a window weight and a translation are at most
 * 1. Where that reaches the greatest finite value of the real type, the
 * distance is infinite. The denominator is the same with max(1, |b_j|) in
 * place of max(1, |a_j|) max(1, |X_j|), and D for A.
 * A term holds three window weights (each within two roundings, and two
 * products), the translation of its image (5 eps a factor, counted as for
 * extraction: the device's, and the CPU's own in complex128), the phase of
 * the volume, and four products; the weight a or b adds a product, and
 * b = c^2 its rounding, so c = 64 covers it. The denominator is the same
 * with |w_j r_j b_j| in place of |w_j r_j a_j| |X_j| and D for A. eps is
 * the machine epsilon of the real type.
 *
 * W(k) is an input, so both sides read the same a and b. A CTF is
 * evaluated on each side, and the two lie within delta(k) of each other,
 * as @ref ctf_distance works it out. A term then adds
 * kappa_j |w_j r_j| delta_j |X_j| to the distance of the numerator and
 * kappa_j |w_j r_j| delta_j (2 |c_j| + delta_j) to that of the
 * denominator, and its moduli take |c_j| + delta_j for |a_j|, which bounds
 * either side's. A delta that is infinite makes the distance infinite.
 *
 * The terms are those the CPU scatters: every inserted sample of every
 * slice, image and shift whose weight is not 0, placed with K computed in
 * the real type as the CPU computes it, on the voxels the accumulators
 * store: g_x >= 0, and -N / 2. A tap of weight 0 adds nothing to the bound
 * but its count, unless its sample or its weight a or b is not finite.
 *
 * @param inputs The inputs of the insertion, as the operation takes them.
 * @param window The window.
 * @param output The output: 0, the numerator, or 1, the denominator.
 * @param weighting How the insertion weighs its samples.
 * @return std::vector<double> One distance per element of the output, in
 * row-major order.
 */
std::vector<double> measure_slice_insertion_distances(
	span<const const_array_ref> inputs,
	const em::gridding_window &window,
	std::size_t output,
	const slice_insertion_weighting &weighting =
		slice_insertion_weighting::unit()
);

/**
 * @brief Make the tolerance of an output of an insertion of slices.
 *
 * @param window The window.
 * @param output The output: 0, the numerator, or 1, the denominator.
 * @param weighting How the insertion weighs its samples.
 * @return tolerance The distances of @ref measure_slice_insertion_distances,
 * with the special values unspecified.
 */
tolerance make_slice_insertion_tolerance(
	const em::gridding_window &window,
	std::size_t output,
	const slice_insertion_weighting &weighting =
		slice_insertion_weighting::unit()
);

} // namespace cuda
} // namespace rexlib
