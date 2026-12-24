// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/operation/operation_declaration_macros.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>
#include <rexlib/em/em_component.hpp>
#include <rexlib/em/ops/alignment/slice_matching_rules.hpp>
#include <rexlib/em/ops/parameters/gridding_window.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

namespace rexlib
{
namespace em
{

REXLIB_DECLARE_OPERATION_TRAITS(
	match_weighted_slices_likelihood,
	em_component,
	REXLIB_OPERANDS("log_posterior"),
	REXLIB_OPERANDS(
		"log_prior",
		"image",
		"volume",
		"transform",
		"shift",
		"spectrum_weight",
		"radial_weight"
	),
	weighted_slice_matching_shape_rule,
	weighted_slice_matching_type_rule
);

/**
 * @brief Score images against the slices of the spectra of volumes, each
 * multiplied by a weight per frequency.
 *
 * Works as match_ctf_slices_likelihood_operation with an input in place of
 * `ctf`: `spectrum_weight`, a real half spectrum with the core axes
 * (n, n / 2 + 1), such as an image of ctf_2d_operation times the envelope
 * of a dose. With W(k) the spectrum weight of the frequency k and S the
 * slice, the projection of a hypothesis is P = W S. The frequency -k that
 * an element also stands for has the same spectrum weight. The image is not
 * multiplied by it, and it does not weigh the terms of the score, as the
 * radial weight does.
 *
 * The other operands, how the batch axes combine, the scored frequencies
 * and the masked hypotheses are those of
 * match_ctf_slices_likelihood_operation. The spectrum weight is not read at
 * the shells after the last one whose radial weight is not 0, as the image
 * is not. Coarse weights change the score as that operation states, with W
 * for c.
 *
 * @see match_ctf_slices_likelihood_operation
 * @see match_slices_likelihood_operation
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API match_weighted_slices_likelihood_operation final
	: public trivial_operation<
		match_weighted_slices_likelihood_operation,
		match_weighted_slices_likelihood_operation_traits
	>
{
public:
	/**
	 * @brief Construct a matching with a gridding window.
	 *
	 * @param window The window that weighs the voxels around a sample.
	 * @param precision How exactly the window weighs the voxels.
	 */
	explicit match_weighted_slices_likelihood_operation(
		const gridding_window &window,
		weight_precision precision = weight_precision::exact
	) noexcept;

	/**
	 * @brief Get the gridding window.
	 *
	 * @return const gridding_window& The window.
	 */
	const gridding_window& get_window() const noexcept;

	/**
	 * @brief Get how exactly the window weighs the voxels.
	 *
	 * @return weight_precision The precision.
	 */
	weight_precision get_weight_precision() const noexcept;

private:
	gridding_window m_window;
	weight_precision m_weight_precision;
};
REXLIB_END_TEMPLATE_BASE

} // namespace em
} // namespace rexlib
