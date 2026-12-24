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
 * @brief Average the product of two half spectra of cubic volumes, the first
 * one conjugated, over their frequency shells.
 *
 * `left` and `right` have the core axes (N, N, N / 2 + 1), the half spectra
 * of two volumes of N voxels along each axis as rfft lays them out, and
 * their batch axes broadcast. `cross_power` has the core axis (N / 2 + 1)
 * after the batch axes. Its element s holds the mean of
 * Re(conj(left) right) over the shell s of the full spectrum.
 *
 * The shells and the number of frequencies an element counts for are those
 * of half_spectrum_radial_average_3d_operation. The imaginary parts of a
 * frequency and its opposite cancel, so the mean of the products themselves
 * over a shell is real, and is this one. The cross power of a half spectrum
 * with itself is what half_spectrum_radial_power_3d_operation gives.
 *
 * @par Precision
 * The products and their sums are computed in double precision, and a mean
 * is rounded once, to the type of `cross_power`.
 *
 * @see half_spectrum_radial_cross_power_2d_operation
 * @see half_spectrum_radial_correlation_3d_operation
 * @see half_spectrum_radial_power_3d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_cross_power_3d,
	em_component,
	REXLIB_OPERANDS("cross_power"),
	REXLIB_OPERANDS("left", "right"),
	half_spectrum_radial_cross_power_3d_shape_rule,
	half_spectrum_radial_cross_power_type_rule
);

} // namespace em
} // namespace rexlib
