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
 * @brief Correlate two half spectra of cubic volumes over each of their
 * frequency shells: the Fourier shell correlation.
 *
 * `left` and `right` have the core axes (N, N, N / 2 + 1), the half spectra
 * of two volumes of N voxels along each axis as rfft lays them out, and
 * their batch axes broadcast. `correlation` has the core axis (N / 2 + 1)
 * after the batch axes. Its element s is the cross power of the shell s, as
 * half_spectrum_radial_cross_power_3d_operation defines it, over the square
 * root of the product of the powers of the shell in `left` and in `right`,
 * as half_spectrum_radial_power_3d_operation defines them.
 *
 * It lies between -1 and 1. Where either power is 0 it is 0, whatever the
 * other half spectrum holds. In any other shell a NaN or an infinity in
 * either half spectrum gives NaN.
 *
 * @par Precision
 * The three sums of a shell and what is made of them are computed in double
 * precision, and the correlation is rounded once, to its type. That holds
 * the squares of every finite complex64 element. Those of complex128 have
 * the range of float64: a shell whose power overflows gives NaN, one whose
 * squares are subnormal is less precise, and one whose squares all vanish
 * has a power of 0.
 *
 * @see half_spectrum_radial_correlation_2d_operation
 * @see half_spectrum_radial_cross_power_3d_operation
 * @see half_spectrum_radial_power_3d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_correlation_3d,
	em_component,
	REXLIB_OPERANDS("correlation"),
	REXLIB_OPERANDS("left", "right"),
	half_spectrum_radial_cross_power_3d_shape_rule,
	half_spectrum_radial_cross_power_type_rule
);

} // namespace em
} // namespace rexlib
