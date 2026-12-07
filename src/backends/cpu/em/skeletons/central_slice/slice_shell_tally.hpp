// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_correlation_kernel.hpp> // editorconfig-checker-disable-line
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
 * @brief Adds the shell sums of a slice correlated with an image to the
 * sums of a kept slice, for one thread.
 *
 * An element has the cross sum of every shell and then the power sum of
 * every shell. The mark of a shift is its weight. A tally correlates the
 * slice with the image once per element, under the selected shifts of
 * that element, and adds the sums of the correlation to those of the
 * element.
 *
 * @tparam T The real type of the operands.
 *
 * @see slice_correlation_kernel
 */
template <typename T>
class slice_shell_tally
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct the tally of a thread.
	 *
	 * @param plan The plan of the operands, with two outputs of a value
	 * per shell.
	 * @param image_input Index of the images among the inputs.
	 */
	slice_shell_tally(
		const slice_matching_layout_plan &plan,
		std::size_t image_input
	);

	/**
	 * @brief Add the shell sums of a slice against an image under its
	 * shifts.
	 *
	 * @param slice The slice, n contiguous rows of n / 2 + 1 samples.
	 * @param image The image.
	 * @param transfer The transfer of the image, n contiguous rows of
	 * n / 2 + 1 values.
	 * @param weights The match weights of the image.
	 * @param shifts The shifts of the image, with those to correlate
	 * under selected.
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
	slice_correlation_kernel<T> m_kernel;
	std::size_t m_shell_count;
	std::vector<std::size_t> m_groups;
	std::vector<std::ptrdiff_t> m_group_elements;
	std::vector<std::vector<std::size_t>> m_group_shifts;
	std::vector<std::vector<T>> m_group_weights;
};

} // namespace cpu
} // namespace rexlib

#include "slice_shell_tally.inl"
