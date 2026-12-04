// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/output_batch.hpp>
#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/em/ops/reconstruction/slice_insertion_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup slice_matching_rules Rules of the slice matchings
 *
 * The operands of a matching of images against slices of the spectrum of a
 * volume. The extent variables are those of the slice insertions, in the
 * same order, and one more: the extent N of the volume, the extent n of an
 * image, 3, 4 and 2. So the cores of the slice insertions describe the
 * operands here too. The output accumulates into the first input.
 *
 * The element types are float32 or float64, shared by every operand. The
 * images and the volumes hold the complex type.
 *
 * @{
 */

/**
 * @brief Core axes of the score of a hypothesis, which has none.
 */
using slice_score_core = core_dimensions<>;

/**
 * @brief Core axis of the shift of an image, one element per axis.
 */
using slice_shift_core = core_dimensions<axis_same_as<4>>;

/**
 * @brief Extent variables of the slice matchings.
 */
using slice_matching_pivots = type_list<
	extent_from_inputs<positive_extent_domain>,
	extent_from_inputs<positive_extent_domain>,
	extent_fixed<3>,
	extent_fixed<4>,
	extent_fixed<2>
>;

/**
 * @brief Shape rule of match_ctf_slices_operation.
 */
using ctf_slice_matching_shape_rule = operand_shape_rule<
	slice_matching_pivots,
	type_list<slice_score_core>,
	type_list<
		slice_score_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_ctf_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of match_ctf_slices_operation.
 */
using ctf_slice_matching_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>>,
	type_list<
		slot_same_as<0>,
		slot_complex_of<0>,
		slot_complex_of<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>
	>
>;

/** @} */

} // namespace em
} // namespace rexlib
