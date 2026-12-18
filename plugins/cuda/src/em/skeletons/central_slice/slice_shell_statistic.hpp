// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "slice_matching_launchers.hpp"

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief The statistic of a matching that sums its hypotheses by shell:
 * per hypothesis and shell, w Re(sum of conj(P) X) and w sum of |P|^2 over
 * the samples of the shell, added to two accumulators of a value per shell.
 *
 * The inputs are the two accumulators, the images, the volumes, the
 * transforms, the shifts, the input of the transfer, the weights of the
 * hypotheses and the radial weights. The weights are the mark: a
 * hypothesis whose weight is 0 adds nothing.
 *
 * A unit of a run is an element of its pairing and an image of it, with a
 * kept element of the columns and one of the shifts. Its stages are the
 * live columns, a block per unit: the marks of its reduced columns and
 * shifts, the sum of the live ones of each column, and the list of its
 * columns with a live mark, in order; the terms, a thread per unit and
 * sample: what the listed columns and their shifts add at the sample, the
 * shifts first summed into one factor as the CPU does; the sums of the
 * terms of each unit by shell; and a fold of the units of each element of
 * the outputs, a thread per element and shell. Every sum is in an order
 * that the shapes alone set.
 *
 * @see em::correlate_ctf_slices_operation
 */
struct slice_shell_statistic
{
	/// Which input is which.
	static constexpr slice_matching_inputs inputs = {
		{{ 0, 1 }},
		7,
		2,
		3,
		4,
		5,
		6,
		8
	};

	/// The weight of a hypothesis that adds nothing.
	static constexpr double skipping_mark = 0.0;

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
 * @brief Tell whether an element of the outputs has several units of a
 * run, whose sums by shell the fold adds up: whether an axis of the
 * pairing or of the images is reduced.
 *
 * @param reduced_pairing The reduced elements of the pairing per kept one.
 * @param reduced_images The reduced images per kept one.
 */
constexpr bool folds_shell_units(
	std::int64_t reduced_pairing,
	std::int64_t reduced_images
) noexcept
{
	return reduced_pairing * reduced_images > 1;
}

/**
 * @brief Add the bytes of the arrays of the shells to the scratch of a run.
 *
 * @see slice_matching_run_rules
 */
void measure_shell_scratch(
	const slice_matching_layout &layout,
	const slice_matching_run_extents &extents,
	slice_matching_scratch_sizes &sizes
) noexcept;

} // namespace cuda
} // namespace rexlib
