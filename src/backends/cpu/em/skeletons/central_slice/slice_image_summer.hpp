// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "shift_selection.hpp"
#include "slice_sum_kernel.hpp"
#include "summed_slice.hpp"

#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Sums the images of the slices that share a transform.
 *
 * A sum holds every image under one kept element and one transform, each
 * under its shifts and their weights, added in the order of the images and
 * then of the shifts. A shift whose weight is 0 adds nothing, and an image
 * without another shift is not read.
 *
 * A sum is started once and then receives its rows. A row takes nothing
 * from the other rows, so the summers of several threads may add different
 * rows to one sum.
 *
 * The summer holds the scratch of its thread: the shifts it summed last
 * and their phase factors.
 *
 * @tparam T The real type of the operands.
 * @tparam SampleWeight The sample weight policy. See
 * slice_insertion_functor.
 */
template <typename T, typename SampleWeight>
class slice_image_summer
{
public:
	using complex_type = std::complex<T>;
	using parameters_type = typename SampleWeight::parameters_type;

	/**
	 * @brief Construct the summer of a thread.
	 *
	 * The plan is read for as long as the summer is used.
	 *
	 * @param plan The plan of the operands.
	 * @param parameters The parameters of the sample weights.
	 */
	slice_image_summer(
		const slice_insertion_layout_plan &plan,
		const parameters_type &parameters
	);

	/**
	 * @brief Start the sum of the images of a slice.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param slice_offsets The offset of each input at the kept element
	 * and the transform of the slice.
	 * @param inputs The inputs.
	 * @param sum Receives the shells of the images that have a shift to
	 * add, and no sample. What it held is discarded.
	 */
	template <typename... Ins>
	void start(
		span<const std::ptrdiff_t> slice_offsets,
		const std::tuple<const Ins*...> &inputs,
		summed_slice<T> &sum
	);

	/**
	 * @brief Add rows of the images of a slice to their sum.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param slice_offsets The offset of each input at the kept element
	 * and the transform of the slice.
	 * @param inputs The inputs.
	 * @param first_row The first row to add.
	 * @param last_row The row after the last row to add.
	 * @param sum The sum, started for the slice.
	 */
	template <typename... Ins>
	void add_rows(
		span<const std::ptrdiff_t> slice_offsets,
		const std::tuple<const Ins*...> &inputs,
		std::size_t first_row,
		std::size_t last_row,
		summed_slice<T> &sum
	);

private:
	template <typename... Ins>
	bool select_image(
		span<const std::ptrdiff_t> slice_offsets,
		const std::tuple<const Ins*...> &inputs,
		std::size_t image
	);

	const slice_insertion_layout_plan *m_plan;
	parameters_type m_parameters;
	slice_sum_kernel<T, SampleWeight> m_kernel;
	shift_selection<T> m_shifts;
	std::vector<T> m_weights;
	std::vector<std::ptrdiff_t> m_offsets;
	joint_cursor m_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_image_summer.inl"
