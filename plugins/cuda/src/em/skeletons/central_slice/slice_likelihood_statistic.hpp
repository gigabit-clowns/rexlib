// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_launchers.hpp"

#include <limits>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The statistic of a matching that scores its hypotheses: per
 * hypothesis, 2 Re(sum of conj(P) X) - sum of |P|^2 over its samples,
 * added to its score.
 *
 * The inputs are the scores to add to, the images, the volumes, the
 * transforms, the shifts, the input of the transfer and the radial
 * weights. The scores to add to are the mark: a hypothesis whose score is
 * minus infinity is not scored, and keeps it.
 *
 * Its stages are a product of a tile of rows, an image and a shift each,
 * by a tile of the columns their row group keeps, the power of each slice
 * per image, and a fold that adds them up in the order of the CPU.
 *
 * @see em::match_ctf_slices_likelihood_operation
 */
struct slice_likelihood_statistic
{
	/// Which input is which.
	static constexpr slice_matching_inputs inputs = {
		{{ 0, slice_matching_inputs::none }},
		0,
		1,
		2,
		3,
		4,
		5,
		6
	};

	/// The mark of a hypothesis that is not scored.
	static constexpr double skipping_mark =
		-std::numeric_limits<double>::infinity();

	/**
	 * @brief Find the stages of a real type.
	 *
	 * @return const slice_matching_statistic_stages* The stages, or null
	 * for a type that has none.
	 */
	static const slice_matching_statistic_stages* find(
		numerical_type real_type
	) noexcept;
};

/**
 * @brief Add the bytes of the arrays of the score to the scratch of a run.
 *
 * @see slice_matching_run_rules
 */
void measure_likelihood_scratch(
	const slice_matching_layout &layout,
	const slice_matching_run_extents &extents,
	slice_matching_scratch_sizes &sizes
) noexcept;

} // namespace cuda
} // namespace rexlib
