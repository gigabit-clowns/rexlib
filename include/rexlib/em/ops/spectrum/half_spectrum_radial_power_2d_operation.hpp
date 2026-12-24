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
 * @brief Average the squared modulus of the half spectrum of square images
 * over its frequency shells.
 *
 * `spectrum` has the core axes (N, N / 2 + 1), the half spectrum of an
 * image of N by N pixels as rfft lays it out. `power` has the core axis
 * (N / 2 + 1) and the batch axes of `spectrum`. Its element s holds the
 * mean of the squared modulus of the full spectrum over the shell s.
 *
 * The shells, the full spectrum and the precision are those of
 * half_spectrum_radial_power_3d_operation, with the frequencies along the
 * y and x axes.
 *
 * @see half_spectrum_radial_power_3d_operation
 * @see half_spectrum_radial_average_2d_operation
 * @see half_spectrum_radial_cross_power_2d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_power_2d,
	em_component,
	REXLIB_OPERANDS("power"),
	REXLIB_OPERANDS("spectrum"),
	half_spectrum_radial_average_2d_shape_rule,
	half_spectrum_radial_power_type_rule
);

} // namespace em
} // namespace rexlib
