// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <complex>
#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds the score of a slice against an image to the sums of a kept
 * slice, for one thread.
 *
 * An element has one sum. A tally adds 2 cross - power to the sum of the
 * element of every selected shift.
 *
 * @tparam T The real type of the operands.
 *
 * @see slice_match_kernel
 */
template <typename T>
class slice_score_tally
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct the tally of a thread.
	 *
	 * @param plan The plan of the operands, with one sum per element.
	 * @param image_input Index of the images among the inputs.
	 */
	slice_score_tally(
		const slice_matching_layout_plan &plan,
		std::size_t image_input
	);

	/**
	 * @brief Add the score of a slice against an image under its shifts.
	 *
	 * @param slice The slice, n contiguous rows of n / 2 + 1 samples.
	 * @param image The image.
	 * @param transfer The transfer of the image, n contiguous rows of
	 * n / 2 + 1 values.
	 * @param weights The match weights of the image.
	 * @param shifts The shifts of the image, with those to score selected.
	 * @param first_element The element of the first shift of the image.
	 * @param sums The sums of the kept slice.
	 */
	void add(
		const complex_type *slice,
		const complex_type *image,
		const T *transfer,
		const slice_match_weights<T> &weights,
		const shift_selection<T> &shifts,
		std::ptrdiff_t first_element,
		double *sums
	);

private:
	slice_match_kernel<T> m_kernel;
	std::size_t m_element_operand;
	std::vector<double> m_cross;
};

} // namespace cpu
} // namespace rexlib

#include "slice_score_tally.inl"
