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
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/em/ops/spectrum/half_spectrum_radial_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup half_spectrum_translation_rules Rules of the translations of
 * half spectra
 *
 * The operands of the operations that translate a signal through its half
 * spectrum. The extent variables are, in order: the extent n of the signal
 * along each axis, and the number of its axes. The half spectrum of a
 * square image has the core axes (n, n / 2 + 1), and its shift (2).
 *
 * The element types are float32 or float64, shared by both operands. The
 * spectra hold the complex type.
 *
 * @{
 */

/**
 * @brief Core axis of the shift of a signal, one element per axis.
 */
using half_spectrum_shift_core = core_dimensions<axis_same_as<1>>;

/**
 * @brief Shape rule of translate_half_spectrum_2d_operation.
 */
using half_spectrum_translation_2d_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<positive_extent_domain>, extent_fixed<2>>,
	type_list<image_half_spectrum_core>,
	type_list<image_half_spectrum_core, half_spectrum_shift_core>,
	trailing_core
>;

/**
 * @brief Type rule of the translations of half spectra.
 */
using half_spectrum_translation_type_rule = operand_type_rule<
	type_list<pivot_from_input<1, single_or_double_type_domain>>,
	type_list<slot_complex_of<0>>,
	type_list<slot_complex_of<0>, slot_same_as<0>>
>;

/** @} */

} // namespace em
} // namespace rexlib
