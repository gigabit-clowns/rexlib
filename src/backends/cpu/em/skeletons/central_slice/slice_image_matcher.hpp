// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_selection.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>

#include <rexlib/core/dispatch/slice_matching_layout_plan.hpp>
#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <complex>
#include <cstddef>
#include <tuple>
#include <type_traits>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Matches slices against the images of a call, for one thread.
 *
 * A match hands the slice, an image and the shifts of the image whose
 * mark does not skip them to the tally of the statistic, which adds them
 * to the sums of a kept slice. An image without such a shift is not read.
 *
 * The matcher holds the scratch of its thread: the match weights of the
 * radial weights it read last, the shifts it matched last, the transfer
 * image it read last and the tally.
 *
 * @tparam T The real type of the operands.
 * @tparam Transfer The transfer of an image. See ctf_transfer.
 * @tparam Statistic The statistic of the hypotheses. See
 * slice_likelihood_statistic.
 */
template <typename T, typename Transfer, typename Statistic>
class slice_image_matcher
{
public:
	using complex_type = std::complex<T>;
	using table_type = typename Transfer::template table_type<T>;
	using reader_type = typename Transfer::template reader_type<T>;
	using tally_type = typename Statistic::template tally_type<T>;

	/**
	 * @brief Construct the matcher of a thread.
	 *
	 * The plan and the table are read for as long as the matcher is used.
	 *
	 * @param plan The plan of the operands.
	 * @param table The transfer images of the call.
	 */
	slice_image_matcher(
		const slice_matching_layout_plan &plan,
		const table_type &table
	);

	/**
	 * @brief Tell whether an image has a shift whose mark does not skip
	 * it.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param slice_offsets The offset of each operand of the group layouts
	 * at the kept and the reduced slice of a slice.
	 * @param image The position of the image in the traversal of its
	 * layout.
	 * @param inputs The inputs.
	 * @return bool True when it has one.
	 */
	template <typename... Ins>
	bool has_live_shift(
		span<const std::ptrdiff_t> slice_offsets,
		std::size_t image,
		const std::tuple<const Ins*...> &inputs
	);

	/**
	 * @brief Match a slice against an image under its shifts.
	 *
	 * @tparam Ins Element types of the inputs.
	 * @param slice The slice, n contiguous rows of n / 2 + 1 samples.
	 * @param slice_offsets The offset of each operand of the group layouts
	 * at the kept and the reduced slice of the slice.
	 * @param image The position of the image in the traversal of its
	 * layout.
	 * @param inputs The inputs.
	 * @param sums The sums of the kept slice.
	 */
	template <typename... Ins>
	void match(
		const complex_type *slice,
		span<const std::ptrdiff_t> slice_offsets,
		std::size_t image,
		const std::tuple<const Ins*...> &inputs,
		double *sums
	);

private:
	template <typename... Ins>
	const T* read_transfer(
		span<const std::ptrdiff_t> slice_offsets,
		span<const std::ptrdiff_t> image_offsets,
		const std::tuple<const Ins*...> &inputs,
		std::true_type has_input
	);

	template <typename... Ins>
	const T* read_transfer(
		span<const std::ptrdiff_t> slice_offsets,
		span<const std::ptrdiff_t> image_offsets,
		const std::tuple<const Ins*...> &inputs,
		std::false_type has_input
	);

	const slice_matching_layout_plan *m_plan;
	reader_type m_reader;
	slice_match_weights<T> m_weights;
	shift_selection<T> m_shifts;
	tally_type m_tally;
	const T *m_radial;
	joint_cursor m_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_image_matcher.inl"
