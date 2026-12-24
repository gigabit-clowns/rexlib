// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/output_batch.hpp>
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
 * The operands of a matching or a correlation of images against slices of
 * the spectrum of a volume. The extent variables are those of the slice
 * insertions: the extent N of the volume, the extent n of an image, 3, 4
 * and 2. So the cores of the slice insertions describe the operands here
 * too. Each output accumulates into the input at its position.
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
 * @brief Shape rule of match_slices_likelihood_operation.
 */
using slice_matching_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
	type_list<slice_score_core>,
	type_list<
		slice_score_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of match_slices_likelihood_operation.
 */
using slice_matching_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>>,
	type_list<
		slot_same_as<0>,
		slot_complex_of<0>,
		slot_complex_of<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>
	>
>;

/**
 * @brief Shape rule of match_weighted_slices_likelihood_operation.
 */
using weighted_slice_matching_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
	type_list<slice_score_core>,
	type_list<
		slice_score_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_half_spectrum_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of match_weighted_slices_likelihood_operation.
 */
using weighted_slice_matching_type_rule = operand_type_rule<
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

/**
 * @brief Shape rule of match_ctf_slices_likelihood_operation.
 */
using ctf_slice_matching_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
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
 * @brief Type rule of match_ctf_slices_likelihood_operation.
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

/**
 * @brief Core axes of a sum per frequency shell of an image.
 */
using slice_shell_core = slice_radial_core;

/**
 * @brief Shape rule of correlate_slices_operation.
 */
using slice_correlation_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
	type_list<slice_shell_core, slice_shell_core>,
	type_list<
		slice_shell_core,
		slice_shell_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_weight_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of correlate_slices_operation.
 */
using slice_correlation_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>, slot_same_as<0>>,
	type_list<
		slot_same_as<0>,
		slot_same_as<0>,
		slot_complex_of<0>,
		slot_complex_of<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>
	>
>;

/**
 * @brief Shape rule of correlate_weighted_slices_operation.
 */
using weighted_slice_correlation_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
	type_list<slice_shell_core, slice_shell_core>,
	type_list<
		slice_shell_core,
		slice_shell_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_half_spectrum_core,
		slice_weight_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of correlate_weighted_slices_operation.
 */
using weighted_slice_correlation_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>, slot_same_as<0>>,
	type_list<
		slot_same_as<0>,
		slot_same_as<0>,
		slot_complex_of<0>,
		slot_complex_of<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>
	>
>;

/**
 * @brief Shape rule of correlate_ctf_slices_operation.
 */
using ctf_slice_correlation_shape_rule = operand_shape_rule<
	slice_insertion_pivots,
	type_list<slice_shell_core, slice_shell_core>,
	type_list<
		slice_shell_core,
		slice_shell_core,
		slice_half_spectrum_core,
		volume_half_spectrum_core,
		slice_transform_core,
		slice_shift_core,
		slice_ctf_core,
		slice_weight_core,
		slice_radial_core
	>,
	trailing_core,
	output_batch::accumulated
>;

/**
 * @brief Type rule of correlate_ctf_slices_operation.
 */
using ctf_slice_correlation_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>, slot_same_as<0>>,
	type_list<
		slot_same_as<0>,
		slot_same_as<0>,
		slot_complex_of<0>,
		slot_complex_of<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>,
		slot_same_as<0>
	>
>;

/** @} */

} // namespace em
} // namespace rexlib
