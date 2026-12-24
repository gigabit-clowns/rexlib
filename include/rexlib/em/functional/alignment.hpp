// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <utility>

namespace rexlib
{

class execution_context;

namespace em
{

/**
 * @brief Score images against the slices of the spectra of volumes.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * Its score is added to its prior. The scores along a batch axis that
 * @p log_prior lacks, or holds with an extent of 1, are summed. Pass the
 * prior as @p out to update it in place.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @see match_slices_likelihood_operation
 */
REXLIB_API
array match_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Score images against the slices of the spectra of volumes,
 * with the voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @see match_slices_likelihood_operation
 */
REXLIB_API
array match_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref radial_weights,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Score images against the slices of the spectra of volumes, each
 * multiplied by a weight per frequency.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * Its score is added to its prior. The scores along a batch axis that
 * @p log_prior lacks, or holds with an extent of 1, are summed. Pass the
 * prior as @p out to update it in place.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param spectrum_weights The real weight of each frequency of the slices,
 * with the core axes (n, n / 2 + 1), such as a contrast transfer function.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @see match_weighted_slices_likelihood_operation
 */
REXLIB_API
array match_weighted_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref spectrum_weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Score images against the slices of the spectra of volumes, each
 * multiplied by a weight per frequency,
 * with the voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param spectrum_weights The real weight of each frequency of the slices,
 * with the core axes (n, n / 2 + 1), such as a contrast transfer function.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @see match_weighted_slices_likelihood_operation
 */
REXLIB_API
array match_weighted_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref spectrum_weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Score images against the slices of the spectra of volumes, seen
 * through their contrast transfer function.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * Its score is added to its prior. The scores along a batch axis that
 * @p log_prior lacks, or holds with an extent of 1, are summed. Pass the
 * prior as @p out to update it in place.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param ctf The defocus along and across the astigmatism, in angstroms,
 * the angle of the astigmatism and the phase shift, in radians, of each
 * image, with the core axis (4).
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel of the images, in angstroms.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @throws std::invalid_argument When the pixel size is not finite and
 * positive.
 *
 * @see match_ctf_slices_likelihood_operation
 */
REXLIB_API
array match_ctf_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Score images against the slices of the spectra of volumes, seen
 * through their contrast transfer function, with the voxels weighed as
 * exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param log_prior The prior of each hypothesis, without core axes. A
 * hypothesis whose prior is negative infinity is not scored.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param ctf The defocus along and across the astigmatism, in angstroms,
 * the angle of the astigmatism and the phase shift, in radians, of each
 * image, with the core axis (4).
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel of the images, in angstroms.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The prior plus the scores, with the shape of @p log_prior.
 *
 * @throws std::invalid_argument When the pixel size is not finite and
 * positive.
 *
 * @see match_ctf_slices_likelihood_operation
 */
REXLIB_API
array match_ctf_slices_likelihood(
	const_array_ref log_prior,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	weight_precision precision,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, shell
 * by shell.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * For every frequency shell, the product of its image and its projection
 * and the power of its projection are added, times its weight, to
 * @p cross and @p power. The sums along a batch axis that the accumulators
 * lack, or hold with an extent of 1, are added up. Pass the accumulators
 * as @p cross_out and @p power_out to update them in place.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @see correlate_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, shell
 * by shell,
 * with the voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @see correlate_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, each
 * multiplied by a weight per frequency, shell by shell.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * For every frequency shell, the product of its image and its projection
 * and the power of its projection are added, times its weight, to
 * @p cross and @p power. The sums along a batch axis that the accumulators
 * lack, or hold with an extent of 1, are added up. Pass the accumulators
 * as @p cross_out and @p power_out to update them in place.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param spectrum_weights The real weight of each frequency of the slices,
 * with the core axes (n, n / 2 + 1), such as a contrast transfer function.
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @see correlate_weighted_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_weighted_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref spectrum_weights,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, each
 * multiplied by a weight per frequency, shell by shell,
 * with the voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param spectrum_weights The real weight of each frequency of the slices,
 * with the core axes (n, n / 2 + 1), such as a contrast transfer function.
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @see correlate_weighted_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_weighted_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref spectrum_weights,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	weight_precision precision,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, seen
 * through their contrast transfer function, shell by shell.
 *
 * Every combination of the batch elements of the inputs is a hypothesis.
 * For every frequency shell, the product of its image and its projection
 * and the power of its projection are added, times its weight, to
 * @p cross and @p power. The sums along a batch axis that the accumulators
 * lack, or hold with an extent of 1, are added up. Pass the accumulators
 * as @p cross_out and @p power_out to update them in place.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param ctf The defocus along and across the astigmatism, in angstroms,
 * the angle of the astigmatism and the phase shift, in radians, of each
 * image, with the core axis (4).
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel of the images, in angstroms.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @throws std::invalid_argument When the pixel size is not finite and
 * positive.
 *
 * @see correlate_ctf_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_ctf_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, seen
 * through their contrast transfer function, shell by shell, with the
 * voxels weighed as exactly as a precision asks.
 *
 * As the overload without it, which is exact.
 *
 * @param cross The accumulator of the products of each frequency shell,
 * with the core axis (n / 2 + 1).
 * @param power The accumulator of the powers of each frequency shell, with
 * the shape of @p cross.
 * @param images The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param volumes The half spectra of the volumes, with the core axes
 * (N, N, N / 2 + 1).
 * @param transforms The 3x4 transforms from a volume to its projection.
 * @param shifts The translations (x, y) added to those of the transforms,
 * in pixels, with the core axis (2).
 * @param ctf The defocus along and across the astigmatism, in angstroms,
 * the angle of the astigmatism and the phase shift, in radians, of each
 * image, with the core axis (4).
 * @param weights The weight of each hypothesis, without core axes. A
 * hypothesis whose weight is 0 adds nothing.
 * @param radial_weights The weight of each frequency shell, with the core
 * axis (n / 2 + 1).
 * @param window The window that weighs the voxels around a sample.
 * @param optics The optics of the microscope.
 * @param pixel_size The size of a pixel of the images, in angstroms.
 * @param precision How exactly the window weighs the voxels.
 * @param context The execution context used for dispatching.
 * @param cross_out Optional output parameter to be re-used for the
 * products.
 * @param power_out Optional output parameter to be re-used for the powers.
 * @return std::pair<array, array> The products and the powers, with the
 * shapes of @p cross and @p power.
 *
 * @throws std::invalid_argument When the pixel size is not finite and
 * positive.
 *
 * @see correlate_ctf_slices_operation
 */
REXLIB_API
std::pair<array, array> correlate_ctf_slices(
	const_array_ref cross,
	const_array_ref power,
	const_array_ref images,
	const_array_ref volumes,
	const_array_ref transforms,
	const_array_ref shifts,
	const_array_ref ctf,
	const_array_ref weights,
	const_array_ref radial_weights,
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	weight_precision precision,
	const execution_context &context,
	array *cross_out = nullptr,
	array *power_out = nullptr
);

} // namespace em
} // namespace rexlib
