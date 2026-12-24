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
 * @brief Average the squared modulus of the half spectrum of cubic volumes
 * over its frequency shells.
 *
 * `spectrum` has the core axes (N, N, N / 2 + 1), the half spectrum of a
 * volume of N voxels along each axis as rfft lays it out. `power` has the
 * core axis (N / 2 + 1) and the batch axes of `spectrum`. Its element s
 * holds the mean of the squared modulus of the full spectrum over the
 * shell s.
 *
 * The shells and the number of frequencies an element counts for are those
 * of half_spectrum_radial_average_3d_operation: the power is the radial
 * average of what ops::abs2_operation gives for `spectrum`.
 *
 * @par Precision
 * The squared moduli and their sums are computed in double precision, and
 * a mean is rounded once, to the type of `power`. A mean that float32
 * holds is therefore right where the squared moduli of a complex64
 * spectrum are beyond the range of float32, or below it, and ops::abs2
 * gives infinities or zeros.
 *
 * @see half_spectrum_radial_power_2d_operation
 * @see half_spectrum_radial_average_3d_operation
 * @see half_spectrum_radial_cross_power_3d_operation
 */
REXLIB_DECLARE_OPERATION(
	half_spectrum_radial_power_3d,
	em_component,
	REXLIB_OPERANDS("power"),
	REXLIB_OPERANDS("spectrum"),
	half_spectrum_radial_average_3d_shape_rule,
	half_spectrum_radial_power_type_rule
);

} // namespace em
} // namespace rexlib
