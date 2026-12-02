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
 * @brief Spread a value per frequency shell over the half spectrum of
 * cubic volumes.
 *
 * `profile` has the core axis (N / 2 + 1), one element per shell.
 * `spectrum` has the core axes (N, N, N / 2 + 1), the half spectrum of a
 * volume of N voxels along each axis as rfft lays it out, and the batch
 * axes of `profile`. Each of its elements holds the element of `profile`
 * for the shell of its frequency, and 0 when the frequency belongs to no
 * shell. The shells are those of
 * half_spectrum_radial_average_3d_operation.
 *
 * The operation is constructed from the extent N. It throws
 * std::invalid_argument when the extent is zero.
 *
 * @see half_spectrum_radial_average_3d_operation
 * @see radial_half_spectrum_2d_operation
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	radial_half_spectrum_3d,
	em_component,
	REXLIB_OPERANDS("spectrum"),
	REXLIB_OPERANDS("profile"),
	radial_half_spectrum_3d_shape_rule,
	ops::signal_extent,
	half_spectrum_radial_type_rule
);

} // namespace em
} // namespace rexlib
