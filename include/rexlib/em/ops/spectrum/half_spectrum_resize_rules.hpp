// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_rules.hpp>
#include <rexlib/ops/rules/axis_half_spectrum_of.hpp>
#include <rexlib/ops/rules/extent_of.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup half_spectrum_resize_rules Rules of the resizing of half
 * spectra
 *
 * The operands of the operations that sample the half spectrum of a signal
 * on another extent. The extent variables are, in order: the extent n of
 * the signal along each axis, and the extent m it is resized to, which the
 * operation names. The half spectrum of a square image has the core axes
 * (n, n / 2 + 1), and resized (m, m / 2 + 1). That of a cubic volume has
 * (n, n, n / 2 + 1), and resized (m, m, m / 2 + 1).
 *
 * The element type is a complex one, shared by both operands.
 *
 * @{
 */

/**
 * @brief Core axes of the resized half spectrum of a square image.
 */
using resized_image_half_spectrum_core = core_dimensions<
	axis_same_as<1>,
	ops::axis_half_spectrum_of<1>
>;

/**
 * @brief Core axes of the resized half spectrum of a cubic volume.
 */
using resized_volume_half_spectrum_core = core_dimensions<
	axis_same_as<1>,
	axis_same_as<1>,
	ops::axis_half_spectrum_of<1>
>;

/**
 * @brief Shape rule of resize_half_spectrum_2d_operation.
 */
using half_spectrum_resize_2d_shape_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<positive_extent_domain>,
		extent_from_operation<ops::extent_of, positive_extent_domain>
	>,
	type_list<resized_image_half_spectrum_core>,
	type_list<image_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Shape rule of resize_half_spectrum_3d_operation.
 */
using half_spectrum_resize_3d_shape_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<positive_extent_domain>,
		extent_from_operation<ops::extent_of, positive_extent_domain>
	>,
	type_list<resized_volume_half_spectrum_core>,
	type_list<cubic_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Type rule of the resizing of half spectra.
 */
using half_spectrum_resize_type_rule =
	ops::unary_homogeneous_rule<complex_type_domain>;

/** @} */

} // namespace em
} // namespace rexlib
