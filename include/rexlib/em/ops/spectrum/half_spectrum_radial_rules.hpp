// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/numerical_type_domain_tags.hpp>
#include <rexlib/core/operation/shape_rule/core_dimensions.hpp>
#include <rexlib/core/operation/shape_rule/extent_pivot.hpp>
#include <rexlib/core/operation/shape_rule/extent_slot.hpp>
#include <rexlib/core/operation/shape_rule/operand_shape_rule.hpp>
#include <rexlib/core/operation/shape_rule/positive_extent_domain.hpp>
#include <rexlib/core/operation/shape_rule/trailing_core.hpp>
#include <rexlib/core/operation/type_rule/operand_type_rule.hpp>
#include <rexlib/ops/rules/axis_half_spectrum_of.hpp>
#include <rexlib/ops/rules/extent_of.hpp>
#include <rexlib/ops/rules/type_rules.hpp>

namespace rexlib
{
namespace em
{

/**
 * @defgroup half_spectrum_radial_rules Rules of the radial operations on
 * half spectra
 *
 * The operands of the operations that relate a half spectrum to a value
 * per frequency shell. The extent variable is the extent N of the signal
 * along each axis. The half spectrum of a square image has the core axes
 * (N, N / 2 + 1), that of a cubic volume (N, N, N / 2 + 1), and a radial
 * profile (N / 2 + 1), one element per shell.
 *
 * The element types are float32 or float64, shared by every operand. Where
 * a half spectrum is complex, it has the complex type of that precision.
 * The batch axes of two half spectra broadcast.
 *
 * @{
 */

/**
 * @brief Core axes of the half spectrum of a square image.
 */
using image_half_spectrum_core = core_dimensions<
	axis_same_as<0>,
	ops::axis_half_spectrum_of<0>
>;

/**
 * @brief Core axes of the half spectrum of a cubic volume.
 */
using cubic_half_spectrum_core = core_dimensions<
	axis_same_as<0>,
	axis_same_as<0>,
	ops::axis_half_spectrum_of<0>
>;

/**
 * @brief Core axis of a value per frequency shell.
 */
using radial_profile_core = core_dimensions<ops::axis_half_spectrum_of<0>>;

/**
 * @brief Shape rule of half_spectrum_radial_average_2d_operation and
 * half_spectrum_radial_power_2d_operation.
 */
using half_spectrum_radial_average_2d_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<positive_extent_domain>>,
	type_list<radial_profile_core>,
	type_list<image_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Shape rule of half_spectrum_radial_average_3d_operation and
 * half_spectrum_radial_power_3d_operation.
 */
using half_spectrum_radial_average_3d_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<positive_extent_domain>>,
	type_list<radial_profile_core>,
	type_list<cubic_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Shape rule of half_spectrum_radial_cross_power_2d_operation and
 * half_spectrum_radial_correlation_2d_operation.
 */
using half_spectrum_radial_cross_power_2d_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<positive_extent_domain>>,
	type_list<radial_profile_core>,
	type_list<image_half_spectrum_core, image_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Shape rule of half_spectrum_radial_cross_power_3d_operation and
 * half_spectrum_radial_correlation_3d_operation.
 */
using half_spectrum_radial_cross_power_3d_shape_rule = operand_shape_rule<
	type_list<extent_from_inputs<positive_extent_domain>>,
	type_list<radial_profile_core>,
	type_list<cubic_half_spectrum_core, cubic_half_spectrum_core>,
	trailing_core
>;

/**
 * @brief Shape rule of radial_half_spectrum_2d_operation.
 */
using radial_half_spectrum_2d_shape_rule = operand_shape_rule<
	type_list<extent_from_operation<ops::extent_of, positive_extent_domain>>,
	type_list<image_half_spectrum_core>,
	type_list<radial_profile_core>,
	trailing_core
>;

/**
 * @brief Shape rule of radial_half_spectrum_3d_operation.
 */
using radial_half_spectrum_3d_shape_rule = operand_shape_rule<
	type_list<extent_from_operation<ops::extent_of, positive_extent_domain>>,
	type_list<cubic_half_spectrum_core>,
	type_list<radial_profile_core>,
	trailing_core
>;

/**
 * @brief Shape rule of half_spectrum_radial_count_2d_operation and
 * half_spectrum_radial_count_3d_operation.
 */
using half_spectrum_radial_count_shape_rule = operand_shape_rule<
	type_list<extent_from_operation<ops::extent_of, positive_extent_domain>>,
	type_list<radial_profile_core>,
	type_list<>,
	trailing_core
>;

/**
 * @brief Type rule of half_spectrum_radial_count_2d_operation and
 * half_spectrum_radial_count_3d_operation.
 */
using half_spectrum_radial_count_type_rule =
	ops::nullary_free_rule<single_or_double_type_domain>;

/**
 * @brief Type rule of the radial operations on real half spectra.
 */
using half_spectrum_radial_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, single_or_double_type_domain>>,
	type_list<slot_same_as<0>>,
	type_list<slot_same_as<0>>
>;

/**
 * @brief The element types of a complex half spectrum the radial operations
 * take.
 */
using complex_half_spectrum_type_domain = domain_union<
	single_type_domain<numerical_type::complex_float32>,
	single_type_domain<numerical_type::complex_float64>
>;

/**
 * @brief Type rule of the radial powers of complex half spectra: the
 * powers have the real type of the half spectrum.
 */
using half_spectrum_radial_power_type_rule =
	ops::unary_real_of_rule<complex_half_spectrum_type_domain>;

/**
 * @brief Type rule of the radial cross powers and correlations of two
 * complex half spectra: both have the same type, and the results its real
 * type.
 */
using half_spectrum_radial_cross_power_type_rule = operand_type_rule<
	type_list<pivot_from_input<0, complex_half_spectrum_type_domain>>,
	type_list<slot_real_of<0>>,
	type_list<slot_same_as<0>, slot_same_as<0>>
>;

/** @} */

} // namespace em
} // namespace rexlib
