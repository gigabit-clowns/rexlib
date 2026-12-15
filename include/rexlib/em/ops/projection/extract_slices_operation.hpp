// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>
#include <rexlib/em/ops/projection/slice_extraction_rules.hpp>
#include <rexlib/ops/parameters/signal_extent.hpp>

#include <cstddef>

namespace rexlib
{
namespace em
{

REXLIB_DECLARE_PARAMETRIC_OPERATION_TRAITS(
	extract_slices,
	em_component,
	REXLIB_OPERANDS("slice"),
	REXLIB_OPERANDS("volume", "transform", "radial_weight"),
	slice_extraction_shape_rule,
	ops::signal_extent,
	slice_extraction_type_rule
);

/**
 * @brief Extract the spectra of projections from the spectrum of a volume.
 *
 * By the central slice theorem, the spectrum of a projection of a volume
 * is a central plane of the spectrum of the volume. The operation samples
 * that plane for each transform. It is the adjoint of
 * insert_slices_operation, and shares its conventions.
 *
 * @par Operands
 * - `volume`: half spectra of cubic volumes, with the core axes
 *   (N, N, N / 2 + 1), as rfftn returns them.
 * - `transform`: 3x4 matrices [A | t], one per slice.
 * - `radial_weight`: a weight per frequency shell, with the core axis
 *   (n / 2 + 1).
 * - `slice`: half spectra of square images, with the core axes
 *   (n, n / 2 + 1), as rfft2 returns them.
 *
 * The operation names the extent n of a slice. An overlap between the
 * output and an input gives unspecified values.
 *
 * @par Batches
 * The batch axes of all inputs broadcast together, and the output has the
 * broadcast batch axes. For example, volumes of batch (K, 1) and transforms
 * of batch (B) extract B slices from each of K volumes.
 *
 * @par Coordinates
 * The x axis is the last axis, y the one before it and z the one before
 * that. The origin of an image or a volume of extent m lies at the index
 * m / 2, rounded down, along each axis.
 *
 * @par Geometry
 * The transform maps the point p = (x, y, z) of the volume, in voxels from
 * its origin, to the point A p + t. Its first two coordinates are the
 * (x, y) of the image, in pixels from its origin. The image is the
 * projection of the volume along the third coordinate. Only the first two
 * rows of the transform are read, and A need not be orthonormal.
 *
 * @par Frequencies
 * A frequency is a signed index: numpy.fft.fftfreq times the extent along
 * the y and z axes, and numpy.fft.rfftfreq times the extent along the x
 * axis. The frequency k = (k_x, k_y) of a slice reads the volume at the
 * frequency K = (N / n) transpose(A2) k, where A2 holds the first two rows
 * of A. An N larger than n therefore reads a padded volume.
 *
 * @par Extraction
 * The volume is read around K with the weight kappa(g - K) of the gridding
 * window. With r the radial weight of the shell of k, c = (n / 2, n / 2)
 * and C = (N / 2, N / 2, N / 2), both rounded down, and t2 the first two
 * elements of t:
 * - slice[k] = r exp(-2 pi i k . (c + t2) / n)
 *   sum over g of kappa(g - K) V(g) exp(2 pi i g . C / N)
 *
 * The sum runs over the voxels g of the full spectrum of the volume.
 * `volume` holds the voxels with g_x >= 0; one with g_x < 0 is the
 * conjugate of the voxel at -g. A voxel beyond N / 2 in magnitude along
 * any axis adds nothing. Along each axis of an even N, x included, the
 * frequencies N / 2 and -N / 2 are the same element. So the volume is the
 * plain spectrum of a volume with its origin at C, and the slices are the
 * plain spectra of images with their origin at c.
 *
 * @par Weight precision
 * The operation names a weight_precision, exact by default. With coarse
 * and the linear window, the weight of each of the 8 voxels around K may
 * differ from kappa(g - K) by up to 2^-6, so an element may differ from
 * the one above by up to |r| 2^-6 times the sum of |V(g)| over those
 * voxels. Which weights are used is the backend's and the device's: such
 * results need not agree between backends, devices or driver versions.
 * Every other window, and exact, weigh each voxel by kappa(g - K).
 *
 * @par Extracted frequencies
 * An element of the slice is 0 when insert_slices_operation would not
 * insert its frequency:
 * - its shell, |k| rounded to the nearest integer with halves up, exceeds
 *   n / 2 rounded down;
 * - n is even and its x or y frequency is n / 2 or -n / 2;
 * - the radial weight of its shell is 0.
 *
 * @par Adjoint
 * The operation is the adjoint of insert_slices_operation over full
 * spectra. Let X be the half spectra of real images and V the half
 * spectrum of a real volume. With the same window, transforms and radial
 * weights, let P be the numerator insert_slices_operation makes of X with
 * no shift and a weight of 1, and S the slices this operation extracts
 * from V. Then:
 * - sum over g of m(g) Re(conj(V[g]) P[g]) =
 *   sum over k of m(k) Re(conj(S[k]) X[k])
 *
 * The first sum runs over the elements of the volume and the second over
 * those of every slice. m is the multiplicity of an element of a half
 * spectrum: 2 when the element also stands for its opposite frequency, and
 * 1 when its x frequency is 0 or half an even extent.
 *
 * @see insert_slices_operation
 * @see gridding_window
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API extract_slices_operation final
	: public parametric_operation<
		extract_slices_operation,
		extract_slices_operation_traits
	>
{
public:
	/**
	 * @brief Construct an extraction of slices of an extent.
	 *
	 * @param extent The number of pixels n along each axis of a slice.
	 * @param window The window that weighs the voxels around a sample.
	 * @param precision How exactly the window weighs them.
	 *
	 * @throws std::invalid_argument When @p extent is zero.
	 */
	extract_slices_operation(
		std::size_t extent,
		const gridding_window &window,
		weight_precision precision = weight_precision::exact
	);

	/**
	 * @brief Get the gridding window.
	 *
	 * @return const gridding_window& The window.
	 */
	const gridding_window& get_window() const noexcept;

	/**
	 * @brief Get how exactly the window weighs the voxels.
	 *
	 * @return weight_precision The precision.
	 */
	weight_precision get_weight_precision() const noexcept;

private:
	gridding_window m_window;
	weight_precision m_weight_precision;
};
REXLIB_END_TEMPLATE_BASE

} // namespace em
} // namespace rexlib
