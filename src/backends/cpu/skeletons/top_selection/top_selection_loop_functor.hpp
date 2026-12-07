// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>
#include <backends/cpu/skeletons/scan/scan_run.hpp>
#include <backends/cpu/skeletons/top_selection/top_selection_heap.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Functor selecting along one axis the elements an order puts
 * first.
 *
 * Along the axis the source holds n elements and both results hold k, at
 * most n. A line is the elements of an operand along the axis. Of every
 * line of the source, the values are the k elements that go before the
 * others, each before the next, and the indices are their positions along
 * the line. An element goes before another as top_selection_heap tells, so
 * the results do not depend on the strides or on the threads.
 *
 * The elements kept of a line are held in the results while the source is
 * read, as a heap: the worst of them is at the first position of the line.
 * A source element that does not go before it is left out with one
 * comparison. Where the elements offered are contiguous, and for lines
 * selected together the worst ones kept too, they are taken in groups of
 * at most REXLIB_TOP_SELECTION_GROUP_SIZE. A group is first asked whether
 * any of its elements is to be kept, and one with none is left out whole.
 * The question is not asked after a group that kept two elements or more.
 *
 * A batch element whose slabs hold one element is one line, selected on
 * its own. Any other is selected in blocks. A block is a range of the
 * positions of a slab, each a line. The source is read a slab at a time,
 * from the first to the last, and every element of a slab is offered to
 * its own line.
 *
 * The threads take the batch elements where there are enough of them.
 * Otherwise they share the work of each batch element. Of a batch element
 * selected in blocks, every thread selects a block of its own, of no fewer
 * positions of a slab than the functor is given. One thread selects a
 * batch element whose slabs hold fewer than two such blocks. A line is
 * cut into chunks of consecutive elements: every thread keeps the elements
 * of a chunk that go first, in arrays of its own, and they are then offered
 * to the results a chunk after another. A line of n elements is cut into
 * at most the square root of n / k chunks, none of less than a grain of
 * work, and only when they are more than the batch elements.
 *
 * The results must not overlap the source.
 *
 * @tparam Order The order of the selection, as top_selection_heap takes it.
 * It also answers `order.branchless(x, y)`: what `order(x, y)` answers,
 * computed without a branch. A group is asked with it.
 * @tparam T The element type of the source and of the values.
 */
template <typename Order, typename T>
class top_selection_loop_functor
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param order The order of the selection.
	 * @param plan The planned iteration. Its operands are the values, the
	 * indices and the source.
	 * @param minimum_block_count The fewest positions of a slab worth a
	 * thread of their own. Not zero.
	 */
	top_selection_loop_functor(
		Order order,
		scan_layout_plan plan,
		std::size_t minimum_block_count
	);

	/**
	 * @brief Select the elements of the source into the results.
	 *
	 * @param outputs Base pointers of the values and of the indices.
	 * @param inputs Base pointer of the source.
	 * @param scratch No scratch is needed.
	 * @param pool The threads to spread the selection over.
	 */
	void operator()(
		const std::tuple<T*, std::int64_t*> &outputs,
		const std::tuple<const T*> &inputs,
		const std::tuple<> &scratch,
		thread_pool &pool
	) const;

private:
	using heap_type = top_selection_heap<Order, T>;
	using run_type = scan_run<3>;

	std::size_t count_line_chunks(std::size_t thread_count) const noexcept;

	void select_batch_element(
		const loop_schedule &inner,
		T *values,
		std::int64_t *indices,
		const T *source
	) const;

	void select_line(
		T *values,
		std::int64_t *indices,
		const T *source
	) const noexcept;

	void select_line_by_chunks(
		const loop_schedule &inner,
		std::size_t chunk_count,
		T *values,
		std::int64_t *indices,
		const T *source
	) const;

	heap_type select_range(
		T *values,
		std::ptrdiff_t value_stride,
		std::int64_t *indices,
		std::ptrdiff_t index_stride,
		const T *source,
		std::size_t begin,
		std::size_t end
	) const noexcept;

	void select_runs(
		span<const run_type> runs,
		T *values,
		std::int64_t *indices,
		const T *source
	) const noexcept;

	void keep_first_slabs(
		span<const run_type> runs,
		T *values,
		std::int64_t *indices,
		const T *source
	) const noexcept;

	bool offer_slab(
		span<const run_type> runs,
		std::size_t position,
		bool asks_groups,
		T *values,
		std::int64_t *indices,
		const T *source
	) const noexcept;

	std::size_t offer_range(
		heap_type &heap,
		const T *worst,
		const T *source,
		std::size_t begin,
		std::size_t end
	) const noexcept;

	std::size_t offer_lines(
		std::size_t position,
		std::size_t begin,
		std::size_t end,
		T *worst,
		std::int64_t *where,
		const T *offered
	) const noexcept;

	bool line_keeps_any(
		const T *offered,
		const T *worst,
		std::size_t count
	) const noexcept;

	bool lines_keep_any(
		const T *offered,
		const T *worst,
		std::size_t count
	) const noexcept;

	heap_type make_heap(T *values, std::int64_t *indices) const noexcept;

	REXLIB_NO_UNIQUE_ADDRESS Order m_order;
	scan_layout_plan m_plan;
	std::size_t m_minimum_block_count;
	std::array<std::ptrdiff_t, 3> m_run_strides;
};

} // namespace cpu
} // namespace rexlib

#include "top_selection_loop_functor.inl"
