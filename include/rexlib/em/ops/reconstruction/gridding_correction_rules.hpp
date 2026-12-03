// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup gridding_correction_rules Rules of the gridding correction
 *
 * The operands of a correction of volumes for a gridding window. The
 * extent variables are the extents of a volume along z, y and x. The input
 * and the output have the core axes of a volume.
 *
 * The element types are float32 or float64, shared by both operands.
 *
 * @{
 */

/**
 * @brief Core axes of a volume.
 */
using gridding_correction_volume_core = core_dimensions<
	axis_same_as<0>,
	axis_same_as<1>,
	axis_same_as<2>
>;

/**
 * @brief Shape rule of correct_gridding_3d_operation.
 */
using gridding_correction_3d_shape_rule = operand_shape_rule<
	type_list<
		extent_from_inputs<>,
		extent_from_inputs<>,
		extent_from_inputs<>
	>,
	type_list<gridding_correction_volume_core>,
	type_list<gridding_correction_volume_core>,
	trailing_core
>;

/**
 * @brief Type rule of correct_gridding_3d_operation.
 */
using gridding_correction_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>>,
	type_list<slot_same_as<0>>
>;

/** @} */

} // namespace em
} // namespace rexlib
