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
 * @brief Average the product of two half spectra of square images, the first
 * one conjugated, over their frequency shells.
 *
 * `left` and `right` have the core axes (N, N / 2 + 1), the half spectra of
 * two images of N by N pixels as rfft lays them out, and their batch axes
 * broadcast. `cross_power` has the core axis (N / 2 + 1) after the batch
 * axes. Its element s holds the mean of Re(conj(left) right) over the shell
 * s of the full spectrum.
 *
 * The shells, the full spectrum and the precision are those of
 * half_spectrum_radial_cross_power_3d_operation, with the frequencies along
 * the y and x axes.
 *
 * @see half_spectrum_radial_cross_power_3d_operation
 * @see half_spectrum_radial_correlation_2d_operation
 * @see half_spectrum_radial_power_2d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_cross_power_2d,
	em_component,
	REXLIB_OPERANDS("cross_power"),
	REXLIB_OPERANDS("left", "right"),
	half_spectrum_radial_cross_power_2d_shape_rule,
	half_spectrum_radial_cross_power_type_rule
);

} // namespace em
} // namespace rexlib
