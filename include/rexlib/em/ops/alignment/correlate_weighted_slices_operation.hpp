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
	correlate_weighted_slices,
	em_component,
	REXLIB_OPERANDS("cross", "power"),
	REXLIB_OPERANDS(
		"cross",
		"power",
		"image",
		"volume",
		"transform",
		"shift",
		"spectrum_weight",
		"weight",
		"radial_weight"
	),
	weighted_slice_correlation_shape_rule,
	weighted_slice_correlation_type_rule
);

/**
 * @brief Correlate images with the slices of the spectra of volumes, each
 * multiplied by a weight per frequency, shell by shell.
 *
 * Works as correlate_ctf_slices_operation with an input in place of `ctf`:
 * `spectrum_weight`, a real half spectrum with the core axes
 * (n, n / 2 + 1), as match_weighted_slices_likelihood_operation takes it.
 * With W(k) the spectrum weight of the frequency k and S the slice, the
 * projection of a hypothesis is P = W S. With a weight of 1, the score
 * match_weighted_slices_likelihood_operation adds is the sum over the
 * shells of 2 cross[s] - power[s].
 *
 * The other operands, how the batch axes combine and the skipped hypotheses
 * are those of correlate_ctf_slices_operation. The spectrum weight is not
 * read at the shells after the last one whose radial weight is not 0, as
 * the image is not. Coarse weights change the sums as that operation
 * states, with W for c.
 *
 * @see correlate_ctf_slices_operation
 * @see correlate_slices_operation
 * @see match_weighted_slices_likelihood_operation
 */
REXLIB_BEGIN_TEMPLATE_BASE
class REXLIB_API correlate_weighted_slices_operation final
	: public trivial_operation<
		correlate_weighted_slices_operation,
		correlate_weighted_slices_operation_traits
	>
{
public:
	/**
	 * @brief Construct a correlation with a gridding window.
	 *
	 * @param window The window that weighs the voxels around a sample.
	 * @param precision How exactly the window weighs the voxels.
	 */
	explicit correlate_weighted_slices_operation(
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
