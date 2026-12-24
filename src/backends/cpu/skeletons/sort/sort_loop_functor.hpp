// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/platform/attributes.hpp>

#include <backends/cpu/numerical/load_store.hpp>
#include <backends/cpu/skeletons/sort/sort_entry_order.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Functor sorting an operand along one axis.
 *
 * A line is the elements of an operand along the axis. The elements of
 * every line are gathered into contiguous entries, which are sorted by
 * merging and then written into the line of the result. The sort is
 * stable, so the result does not depend on the strides or on the threads.
 *
 * Lines whose neighbours are nearer than their own elements are gathered
 * and written in blocks of consecutive lines, a position at a time, of
 * REXLIB_SORT_BLOCK_BYTES of entries at each position. Any other line is a
 * block of its own.
 *
 * The threads take the lines where there are enough of them, each with one
 * block of entries, and as many to spare as a line has, of its own.
 * Otherwise they share the work of each line: every thread sorts a chunk
 * of consecutive entries, and the chunks are then merged in pairs until
 * one is left. The threads share the entries of the result of every merge,
 * so none is merged by one thread alone. No chunk is given less than a
 * grain of work.
 *
 * The result may be the source. It must not overlap it in any other way.
 *
 * @tparam Order The order of the sort. `order.branchless(x, y)` tells,
 * without a branch, whether a value goes before another, and it does not
 * for two equal values.
 * @tparam Entry The class template of what is sorted for each element,
 * such as value_sort_entry, over the type the source is computed in. What
 * its get_result() gives is stored.
 * @tparam Out The element type of the result.
 * @tparam In The element type of the source.
 */
template <
	typename Order,
	template <typename> class Entry,
	typename Out,
	typename In
>
class sort_loop_functor
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param order The order of the sort.
	 * @param plan The planned iteration, whose slabs hold one element. Its
	 * operands are the result and the source.
	 */
	sort_loop_functor(Order order, scan_layout_plan plan);

	/**
	 * @brief Sort the source into the result.
	 *
	 * @param outputs Base pointer of the result.
	 * @param inputs Base pointer of the source.
	 * @param scratch No scratch is needed.
	 * @param pool The threads to spread the sort over.
	 */
	void operator()(
		const std::tuple<Out*> &outputs,
		const std::tuple<const In*> &inputs,
		const std::tuple<> &scratch,
		thread_pool &pool
	) const;

private:
	using entry_type = Entry<typename element_compute_type<In>::type>;

	void sort_lines(
		std::size_t begin,
		std::size_t end,
		Out *result,
		const In *source
	) const;

	void sort_lines_by_chunks(
		const loop_schedule &schedule,
		std::size_t chunk_count,
		Out *result,
		const In *source
	) const;

	const entry_type* sort_by_chunks(
		const loop_schedule &schedule,
		std::size_t chunk_count,
		entry_type *entries,
		entry_type *spare
	) const;

	void merge_chunks(
		std::size_t chunk_size,
		std::size_t begin,
		std::size_t end,
		const entry_type *entries,
		entry_type *merged
	) const noexcept;

	void gather(
		std::size_t line_count,
		std::size_t begin,
		std::size_t end,
		const In *source,
		entry_type *entries
	) const noexcept;

	void scatter(
		std::size_t line_count,
		std::size_t begin,
		std::size_t end,
		const entry_type *entries,
		Out *result
	) const noexcept;

	REXLIB_NO_UNIQUE_ADDRESS sort_entry_order<Order> m_order;
	scan_layout_plan m_plan;
	std::ptrdiff_t m_result_step;
	std::ptrdiff_t m_source_step;
	std::size_t m_block_size;
};

} // namespace cpu
} // namespace rexlib

#include "sort_loop_functor.inl"
