// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @brief Average the half spectrum of cubic volumes over its frequency
 * shells.
 *
 * `spectrum` has the core axes (N, N, N / 2 + 1), the half spectrum of a
 * volume of N voxels along each axis as rfft lays it out. `average` has the
 * core axis (N / 2 + 1) and the batch axes of `spectrum`. Its element s
 * holds the mean of the full spectrum over the shell s.
 *
 * @par Shells
 * A frequency is a signed index: numpy.fft.fftfreq times N along the z and
 * y axes, and numpy.fft.rfftfreq times N along the x axis, the last one.
 * The shell of a frequency is its magnitude rounded to the nearest integer.
 * A frequency whose shell exceeds N / 2, rounded down, belongs to no shell.
 *
 * @par Full spectrum
 * `spectrum` stands for a full spectrum that holds at the frequency -k the
 * value it holds at k. An element therefore stands for two frequencies,
 * and counts twice in the mean, unless its frequency k_x is 0 or, for an
 * even N, N / 2.
 *
 * @see half_spectrum_radial_average_2d_operation
 * @see half_spectrum_radial_count_3d_operation
 * @see half_spectrum_radial_power_3d_operation
 * @see radial_half_spectrum_3d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_average_3d,
	em_component,
	REXLIB_OPERANDS("average"),
	REXLIB_OPERANDS("spectrum"),
	half_spectrum_radial_average_3d_shape_rule,
	half_spectrum_radial_type_rule
);

} // namespace em
} // namespace rexlib
