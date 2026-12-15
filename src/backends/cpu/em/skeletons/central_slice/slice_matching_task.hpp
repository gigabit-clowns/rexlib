// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/reduced_slice_matcher.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume_set.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_sum_writer.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Matches the slices of a call, a kept slice at a time.
 *
 * A run sums what the statistic adds for the reduced slices, the images
 * and the shifts of a kept slice whose mark does not skip them, and writes
 * every output of the kept slice as its accumulator plus its sums. A slice
 * is extracted once and matched against every image under it that has such
 * a shift. A slice without one is not extracted.
 *
 * The sums of an element are added in double precision. What a reduced
 * slice adds is summed first, in the order of its images and then of
 * their shifts. Those sums are then added in the order of the reduced
 * slices. That order depends on the plan alone, whatever the threads and
 * the tuning of a run.
 *
 * A task may spread the inside of a run over threads. It spreads the
 * reduced slices, some at a time, when there are at least as many of them
 * as images that could be spread. Otherwise it spreads the rows of each
 * extraction and, when no two images add to one element, the images.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. See ctf_transfer.
 * @tparam Statistic The statistic of the hypotheses. See
 * slice_score_statistic.
 *
 * @see reduced_slice_matcher
 * @see slice_sum_writer
 */
template <typename T, typename Transfer, typename Statistic>
class slice_matching_task
{
public:
	using table_type = typename Transfer::template table_type<T>;

	/**
	 * @brief Construct a task.
	 *
	 * The plan, the extractor, the volumes and the table are read for as
	 * long as the task is used.
	 *
	 * @param plan The plan of the operands.
	 * @param extractor The extractor of the slices, into n contiguous rows
	 * of n / 2 + 1 samples.
	 * @param volumes The prepared forms of the volumes, with the guard
	 * planes of the extractor or more.
	 * @param disc The samples of a slice the call reads.
	 * @param table The transfer images of the call.
	 * @param tuning The values that size the sums of the reduced slices
	 * summed at a time.
	 * @param inner The threads to spread the inside of a run over.
	 */
	slice_matching_task(
		const slice_matching_layout_plan &plan,
		const slice_extractor<T> &extractor,
		const prepared_slice_volume_set<T> &volumes,
		const slice_disc &disc,
		const table_type &table,
		const slice_matching_tuning &tuning,
		const loop_schedule &inner
	);

	/**
	 * @brief Match a kept slice.
	 *
	 * @tparam Outs Element types of the outputs, all of them T.
	 * @tparam Ins Element types of the inputs.
	 * @param kept_slice The position of the kept slice in the traversal of
	 * its layout.
	 * @param outputs The outputs.
	 * @param inputs The inputs.
	 */
	template <typename... Outs, typename... Ins>
	void run(
		std::size_t kept_slice,
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs
	);

private:
	using matcher_type = reduced_slice_matcher<T, Transfer, Statistic>;

	template <typename... Ins>
	void add_slices(
		span<const std::ptrdiff_t> kept,
		const std::tuple<const Ins*...> &inputs
	);

	template <typename... Ins>
	void add_slice(
		matcher_type &matcher,
		span<const std::ptrdiff_t> kept,
		std::size_t first_slice,
		std::size_t position,
		const std::tuple<const Ins*...> &inputs
	);

	void fold_slices(std::size_t first_slice, std::size_t count) noexcept;

	template <typename... Outs, typename... Ins, std::size_t... I>
	void write(
		span<const std::ptrdiff_t> kept,
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		std::index_sequence<I...>
	);

	const slice_matching_layout_plan *m_plan;
	loop_schedule m_inner;
	std::vector<matcher_type> m_matchers;
	slice_sum_writer<T> m_writer;
	std::size_t m_reduced_count;
	std::size_t m_image_count;
	std::size_t m_sum_count;
	std::size_t m_round_size;
	bool m_spreads_slices;
	std::vector<double> m_sums;
	std::vector<double> m_slice_sums;
	std::vector<unsigned char> m_is_live;
	joint_cursor m_kept_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_matching_task.inl"
