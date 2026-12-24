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
	match_slices_likelihood,
	em_component,
	REXLIB_OPERANDS("log_posterior"),
	REXLIB_OPERANDS(
		"log_prior",
		"image",
		"volume",
		"transform",
		"shift",
		"radial_weight"
	),
	slice_matching_shape_rule,
	slice_matching_type_rule
);

/**
 * @brief Score images against the slices of the spectra of volumes.
 *
 * Works as match_ctf_slices_likelihood_operation without its `ctf` input:
 * an image, a volume, a transform and a shift make a hypothesis, that the
 * image is the projection of the volume they give. Its score is the one
 * that operation defines with a CTF c of 1 at every frequency, so the
 * projection P is the slice S. Coarse weights change the score as that
 * operation states, with 1 for c.
 *
 * The operands, how their batch axes combine, the scored frequencies and
 * the masked hypotheses are those of match_ctf_slices_likelihood_operation.
 *
 * @see match_ctf_slices_likelihood_operation
 * @see match_weighted_slices_likelihood_operation
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API match_slices_likelihood_operation final
	: public trivial_operation<
		match_slices_likelihood_operation,
		match_slices_likelihood_operation_traits
	>
{
public:
	/**
	 * @brief Construct a matching with a gridding window.
	 *
	 * @param window The window that weighs the voxels around a sample.
	 * @param precision How exactly the window weighs the voxels.
	 */
	explicit match_slices_likelihood_operation(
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
