// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/em/ops/reconstruction/slice_insertion_rules.hpp>
#include <rexlib/ops/rules/extent_of.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup slice_extraction_rules Rules of the slice extractions
 *
 * The operands of an extraction of slices from the spectrum of a volume.
 * The extent variables are those of the slice insertions, in the same
 * order: the extent N of the volume, the extent n of a slice, which the
 * operation names, 3 and 4. So the cores of the slice insertions describe
 * the operands here too.
 *
 * The element types are float32 or float64, shared by every operand. The
 * volume and the slices hold the complex type.
 *
 * @{
 */

/**
 * @brief Extent variables of the slice extractions.
 */
using slice_extraction_pivots = type_list<
	extent_from_inputs<positive_extent_domain>,
	extent_from_operation<ops::extent_of, positive_extent_domain>,
	extent_fixed<3>,
	extent_fixed<4>
>;

/**
 * @brief Shape rule of extract_slices_operation.
 */
using slice_extraction_shape_rule = operand_shape_rule<
	slice_extraction_pivots,
	type_list<slice_half_spectrum_core>,
	type_list<
		volume_half_spectrum_core,
		slice_transform_core,
		slice_radial_core
	>,
	trailing_core
>;

/**
 * @brief Type rule of extract_slices_operation.
 */
using slice_extraction_type_rule = operand_type_rule<
	type_list<pivot_from_input<1, single_or_double_type_domain>>,
	type_list<slot_complex_of<0>>,
	type_list<slot_complex_of<0>, slot_same_as<0>, slot_same_as<0>>
>;

/** @} */

} // namespace em
} // namespace rexlib
