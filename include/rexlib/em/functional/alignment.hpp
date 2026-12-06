// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>

namespace rexlib
{

class execution_context;

namespace em
{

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
 * @see match_ctf_slices_operation
 */
REXLIB_API
array match_ctf_slices(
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

} // namespace em
} // namespace rexlib
