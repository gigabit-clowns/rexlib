// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_rules.hpp>
#include <rexlib/ops/parameters/signal_extent.hpp>

namespace rexlib
{
namespace em
{

/**
 * @brief Count the frequencies of the spectrum of a square image in each
 * frequency shell.
 *
 * `count` has the core axis (N / 2 + 1). Its element s holds the number of
 * frequencies in the shell s of the full spectrum of an image of N by N
 * pixels: how many half_spectrum_radial_average_2d_operation takes the mean
 * of. That mean times the count is the sum of the full spectrum over the
 * shell.
 *
 * The shells, the full spectrum and the element type are those of
 * half_spectrum_radial_count_3d_operation, with the frequencies along the y
 * and x axes.
 *
 * @par Nyquist frequencies
 * With an even N, the frequencies whose k_x or k_y is N / 2 or -N / 2 are
 * counted. They lie in the last shell, N / 2, or in none.
 * correlate_ctf_slices_operation leaves them out of its sums, so its sums
 * of that shell are over fewer frequencies than the count. Those of every
 * other shell, and of every shell with an odd N, are over as many as the
 * count.
 *
 * The operation is constructed from the extent N. It throws
 * std::invalid_argument when the extent is zero.
 *
 * @see half_spectrum_radial_average_2d_operation
 * @see half_spectrum_radial_count_3d_operation
 * @see correlate_ctf_slices_operation
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	half_spectrum_radial_count_2d,
	em_component,
	REXLIB_OPERANDS("count"),
	REXLIB_OPERANDS(),
	half_spectrum_radial_count_shape_rule,
	ops::signal_extent,
	half_spectrum_radial_count_type_rule
);

} // namespace em
} // namespace rexlib
