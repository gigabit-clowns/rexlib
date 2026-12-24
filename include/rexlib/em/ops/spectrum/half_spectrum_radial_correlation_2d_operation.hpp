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
 * @brief Correlate two half spectra of square images over each of their
 * frequency shells: the Fourier ring correlation.
 *
 * `left` and `right` have the core axes (N, N / 2 + 1), the half spectra of
 * two images of N by N pixels as rfft lays them out, and their batch axes
 * broadcast. `correlation` has the core axis (N / 2 + 1) after the batch
 * axes. Its element s is the cross power of the shell s over the square
 * root of the product of the powers of the shell in `left` and in `right`,
 * and 0 where either power is 0.
 *
 * The shells, the full spectrum, the values that are not finite and the
 * precision are those of half_spectrum_radial_correlation_3d_operation, with
 * the frequencies along the y and x axes.
 *
 * @see half_spectrum_radial_correlation_3d_operation
 * @see half_spectrum_radial_cross_power_2d_operation
 * @see half_spectrum_radial_power_2d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_correlation_2d,
	em_component,
	REXLIB_OPERANDS("correlation"),
	REXLIB_OPERANDS("left", "right"),
	half_spectrum_radial_cross_power_2d_shape_rule,
	half_spectrum_radial_cross_power_type_rule
);

} // namespace em
} // namespace rexlib
