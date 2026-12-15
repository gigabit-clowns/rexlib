// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume_set.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_extractor.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_image_matcher.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/loops/loop_schedule.hpp>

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
 * @brief Matches the reduced slices of a kept slice against the images of
 * a call, for one thread.
 *
 * The matcher extracts a slice and matches it against every image under
 * it that has a shift whose mark does not skip it. A slice without such
 * an image is not extracted.
 *
 * The matcher holds the scratch of its thread: the slice it extracted
 * last and the scratch of a slice_image_matcher.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. See ctf_transfer.
 * @tparam Statistic The statistic of the hypotheses. See
 * slice_score_statistic.
 */
template <typename T, typename Transfer, typename Statistic>
class reduced_slice_matcher
{
public:
	using complex_type = std::complex<T>;
	using table_type = typename Transfer::template table_type<T>;

	/**
	 * @brief Construct the matcher of a thread.
	 *
	 * The plan, the extractor, the volumes and the table are read for as
	 * long as the matcher is used.
	 *
	 * @param plan The plan of the operands.
	 * @param extractor The extractor of the slices, into n contiguous rows
	 * of n / 2 + 1 samples.
	 * @param volumes The prepared forms of the volumes, with the guard
	 * planes of the extractor or more.
	 * @param disc The samples of a slice the call reads.
	 * @param table The transfer images of the call.
	 */
	reduced_slice_matcher(
		const slice_matching_layout_plan &plan,
		const slice_extractor<T> &extractor,
		const prepared_slice_volume_set<T> &volumes,
		const slice_disc &disc,
		const table_type &table
	);

	/**
	 * @brief Tell whether a reduced slice of a kept slice may have an
	 * image to match.
	 *
	 * None has when the disc is empty. When the marks are the same for
	 * every reduced slice, none has unless an image of the kept slice has
	 * a shift whose mark does not skip it. When the marks change with the
	 * reduced slice, extract tells it of each.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param kept The offset of each operand of the group layouts at the
	 * kept slice.
	 * @param inputs The inputs.
	 * @return bool False when no reduced slice has one.
	 */
	template <typename... Ins>
	bool may_match(
		span<const std::ptrdiff_t> kept,
		const std::tuple<const Ins*...> &inputs
	);

	/**
	 * @brief Extract a reduced slice of a kept slice, unless it has no
	 * image to match.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param kept The offset of each operand of the group layouts at the
	 * kept slice.
	 * @param reduced_slice The position of the reduced slice in the
	 * traversal of its layout.
	 * @param inputs The inputs.
	 * @param inner The threads to spread the rows of the extraction over.
	 * @return bool True when the slice was extracted.
	 */
	template <typename... Ins>
	bool extract(
		span<const std::ptrdiff_t> kept,
		std::size_t reduced_slice,
		const std::tuple<const Ins*...> &inputs,
		const loop_schedule &inner
	);

	/**
	 * @brief Match the slice extracted last against every image, in
	 * their order.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param inputs The inputs.
	 * @param sums The sums to add to, those of a kept slice.
	 */
	template <typename... Ins>
	void match_images(
		const std::tuple<const Ins*...> &inputs,
		double *sums
	);

	/**
	 * @brief Match the slice a matcher extracted last against an image.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param extracted The matcher that holds the slice. It may be this
	 * one.
	 * @param image The position of the image in the traversal of its
	 * layout.
	 * @param inputs The inputs.
	 * @param sums The sums to add to, those of a kept slice.
	 */
	template <typename... Ins>
	void match_image(
		const reduced_slice_matcher &extracted,
		std::size_t image,
		const std::tuple<const Ins*...> &inputs,
		double *sums
	);

private:
	template <typename... Ins>
	bool has_live_image(const std::tuple<const Ins*...> &inputs);

	const slice_matching_layout_plan *m_plan;
	const slice_extractor<T> *m_extractor;
	const prepared_slice_volume_set<T> *m_volumes;
	slice_disc m_disc;
	slice_image_matcher<T, Transfer, Statistic> m_matcher;
	std::size_t m_image_count;
	bool m_marks_step_with_slices;
	std::vector<complex_type> m_slice;
	std::vector<std::ptrdiff_t> m_offsets;
	joint_cursor m_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "reduced_slice_matcher.inl"
