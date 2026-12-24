// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_resize_rules.hpp>
#include <rexlib/ops/parameters/signal_extent.hpp>

namespace rexlib
{
namespace em
{

/**
 * @brief Sample the half spectra of cubic volumes on another extent.
 *
 * `spectrum` has the core axes (n, n, n / 2 + 1), the half spectrum of a
 * volume of n voxels along each axis as rfft3 returns it. `resized` has the
 * core axes (m, m, m / 2 + 1) and the batch axes of `spectrum`.
 *
 * Each element of `resized` holds the element of `spectrum` at its
 * frequency, and 0 when `spectrum` does not hold that frequency. So a
 * smaller m drops the high frequencies, a larger m pads with zeros, and
 * m = n copies.
 *
 * The elements are not scaled. When the volume holds only frequencies that
 * both extents hold, `resized` times (m / n)^3 is the half spectrum of the
 * volume sampled on m voxels along each axis.
 *
 * The operation is constructed from the extent m. It throws
 * std::invalid_argument when the extent is zero.
 *
 * @par Frequencies
 * A frequency is a signed index: numpy.fft.fftfreq times the extent along
 * the z and the y axis, and numpy.fft.rfftfreq times the extent along the
 * x axis, the last one. So `spectrum` holds the frequencies k_z and k_y
 * from -(n / 2) to (n - 1) / 2 and k_x from 0 to n / 2, with integer
 * divisions.
 *
 * For an even extent the plane and the row at half of it hold the negative
 * frequency alone. They are copied as any other: the plane or the row of
 * the opposite frequency is neither added to them nor filled from them.
 *
 * @see resize_half_spectrum_2d_operation
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	resize_half_spectrum_3d,
	em_component,
	REXLIB_OPERANDS("resized"),
	REXLIB_OPERANDS("spectrum"),
	half_spectrum_resize_3d_shape_rule,
	ops::signal_extent,
	half_spectrum_resize_type_rule
);

} // namespace em
} // namespace rexlib
