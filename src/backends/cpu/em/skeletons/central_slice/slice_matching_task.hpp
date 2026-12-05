// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/layout/joint_cursor.hpp>

#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Matches the slices of a call for one thread, a kept slice at a
 * time.
 *
 * A run adds, to every score of a kept slice whose value is not minus
 * infinity, the sum of 2 cross - power over the reduced slices, the images
 * and the shifts reduced into it. The other scores are copied. A slice is
 * extracted once and matched against every image under it that has such a
 * score.
 *
 * The sums of a score are added in double precision, in the order of the
 * reduced slices, then of the images, then of the shifts. That order
 * depends on the plan alone.
 *
 * The task holds the scratch of its thread: a slice, the match weights of
 * the radial weights it read last and the phase factors of the run of
 * shifts it read last.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. See ctf_transfer.
 */
template <typename T, typename Transfer>
class slice_matching_task
{
public:
	using complex_type = std::complex<T>;
	using table_type = typename Transfer::template table_type<T>;
	using reader_type = typename Transfer::template reader_type<T>;

	/**
	 * @brief Construct the task of a thread.
	 *
	 * The plan, the extractor and the table are read for as long as the
	 * task is used.
	 *
	 * @param plan The plan of the operands.
	 * @param extractor The extractor of the slices, into n contiguous rows
	 * of n / 2 + 1 samples.
	 * @param disc The samples of a slice the call reads.
	 * @param table The transfer images of the call.
	 */
	slice_matching_task(
		const slice_matching_layout_plan &plan,
		const slice_extractor<T> &extractor,
		const slice_disc &disc,
		const table_type &table
	);

	/**
	 * @brief Match a kept slice.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param kept_slice The position of the kept slice in the traversal of
	 * its layout.
	 * @param output The scores.
	 * @param inputs The inputs.
	 */
	template <typename... Ins>
	void run(
		std::size_t kept_slice,
		T *output,
		const std::tuple<const Ins*...> &inputs
	);

private:
	bool has_live_score(const T *scores);

	template <typename... Ins>
	void match_image(
		const T *scores,
		const std::tuple<const Ins*...> &inputs
	);

	void write_scores(T *results, const T *scores);

	const slice_matching_layout_plan *m_plan;
	const slice_extractor<T> *m_extractor;
	slice_disc m_disc;
	reader_type m_reader;
	slice_match_kernel<T> m_kernel;
	slice_match_weights<T> m_weights;
	shift_phases<T> m_phases;
	std::size_t m_reduced_count;
	std::size_t m_image_count;
	std::vector<complex_type> m_slice;
	std::vector<double> m_sums;
	std::vector<unsigned char> m_has_phases;
	std::vector<std::size_t> m_live_shifts;
	std::vector<std::size_t> m_live_elements;
	std::vector<double> m_cross;
	const T *m_radial;
	const T *m_shifts;
	joint_cursor m_kept_cursor;
	joint_cursor m_reduced_cursor;
	joint_cursor m_image_cursor;
	joint_cursor m_shift_cursor;
	joint_cursor m_element_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_matching_task.inl"
