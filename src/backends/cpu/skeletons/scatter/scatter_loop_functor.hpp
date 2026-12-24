// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/scan/scan_run.hpp>
#include <backends/cpu/skeletons/scatter/scatter_kernel.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <tuple>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Functor accumulating addends into the elements their positions
 * name along one axis.
 *
 * Along the axis the result and the value hold n elements, at least one,
 * and the addends and their positions hold m. A line is the elements of an
 * operand along the axis. Every line of the result starts as that of the
 * value. Then the addends of the line are accumulated into it as
 * scatter_kernel does, from the first to the last.
 *
 * A batch element whose slabs hold one element is one line, done on its
 * own. Any other is done in blocks. A block is a range of the positions of
 * a slab, each a line. The operands are read a slab at a time, from the
 * first to the last, and every addend of a slab goes to its own line.
 *
 * The threads take the batch elements where there are enough of them.
 * Otherwise they share the positions of the slabs of each batch element. A
 * line is never shared, so the result does not depend on the threads.
 *
 * The result may be the value, which is then not copied. It must not
 * overlap an operand in any other way.
 *
 * @tparam Reducer The reducer that accumulates an addend, as scatter_kernel
 * takes it.
 * @tparam T The element type of the result, the value and the addends.
 */
template <typename Reducer, typename T>
class scatter_loop_functor
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param plan The planned iteration, over the result, the value, the
	 * addends and the positions, in this order.
	 * @param minimum_block_count The fewest positions of a slab worth a
	 * thread of their own. Not zero.
	 */
	scatter_loop_functor(
		scan_layout_plan plan,
		std::size_t minimum_block_count
	);

	/**
	 * @brief Accumulate the addends.
	 *
	 * @param outputs Base pointer of the result.
	 * @param inputs Base pointers of the value, the positions and the
	 * addends.
	 * @param scratch No scratch is needed.
	 * @param pool The threads to spread the work over.
	 */
	void operator()(
		const std::tuple<T*> &outputs,
		const std::tuple<const T*, const std::int64_t*, const T*> &inputs,
		const std::tuple<> &scratch,
		thread_pool &pool
	) const;

private:
	using run_type = scan_run<4>;

	void scatter_batch_element(
		const loop_schedule &inner,
		T *result,
		const T *value,
		const T *addends,
		const std::int64_t *positions
	) const;

	void copy_line(T *result, const T *value) const noexcept;

	void copy_runs(
		span<const run_type> runs,
		T *result,
		const T *value
	) const;

	void scatter_runs(
		span<const run_type> runs,
		T *result,
		const T *addends,
		const std::int64_t *positions
	) const;

	scan_layout_plan m_plan;
	scatter_kernel<Reducer> m_kernel;
	std::size_t m_minimum_block_count;
	bool m_steps_together;
};

} // namespace cpu
} // namespace rexlib

#include "scatter_loop_functor.inl"
