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
 * @brief Count the frequencies of the spectrum of a cubic volume in each
 * frequency shell.
 *
 * `count` has the core axis (N / 2 + 1). Its element s holds the number of
 * frequencies in the shell s of the full spectrum of a volume of N voxels
 * along each axis: how many half_spectrum_radial_average_3d_operation takes
 * the mean of. That mean times the count is the sum of the full spectrum
 * over the shell.
 *
 * The shells and the full spectrum are those of
 * half_spectrum_radial_average_3d_operation: an element of the half
 * spectrum counts twice, unless its frequency k_x is 0 or, for an even N,
 * N / 2. The frequencies beyond the shell N / 2, rounded down, are not
 * counted.
 *
 * @par Element type
 * `count` is of float32 or float64, as the averages are, and its type is
 * that of the array the operation writes. A count its type does not
 * represent is rounded to the nearest value it does. float64 holds every
 * count exactly. float32 holds every one up to 2^24, which the shells of a
 * volume exceed only past 2300 voxels along each axis.
 *
 * The operation is constructed from the extent N. It throws
 * std::invalid_argument when the extent is zero.
 *
 * @see half_spectrum_radial_average_3d_operation
 * @see half_spectrum_radial_count_2d_operation
 */
REXLIB_DECLARE_PARAMETRIC_OPERATION(
	half_spectrum_radial_count_3d,
	em_component,
	REXLIB_OPERANDS("count"),
	REXLIB_OPERANDS(),
	half_spectrum_radial_count_shape_rule,
	ops::signal_extent,
	half_spectrum_radial_count_type_rule
);

} // namespace em
} // namespace rexlib
