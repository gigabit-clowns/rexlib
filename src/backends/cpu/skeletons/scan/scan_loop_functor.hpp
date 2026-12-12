// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/scan/scan_kernel.hpp>
#include <rexlib/core/dispatch/scan_layout_plan.hpp>
#include <backends/cpu/skeletons/scan/scan_run.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/platform/attributes.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <tuple>

namespace rexlib
{
namespace cpu
{

class loop_schedule;

/**
 * @brief Functor scanning an operand along one axis.
 *
 * It visits the batch elements of its plan and scans each of them. A batch
 * element whose slabs hold one element is scanned as a line. Any other is
 * scanned in blocks. A block is a range of the positions of a slab, and it
 * is scanned from the first slab to the last: at every slab its elements
 * are computed from the same elements of the slab before, a run at a time.
 * A batch element scanned by one thread is one block, so its slabs are
 * computed one after another, whole.
 *
 * The threads take the batch elements where there are enough of them.
 * Otherwise they share the positions of the slabs of each batch element,
 * once for the whole scan: every thread scans a block of its own. No
 * element of a block depends on another block, so the threads never wait
 * for one another.
 *
 * Every element is computed from the same operands in every case, so the
 * result does not depend on the threads.
 *
 * The result may be the value.
 *
 * @tparam Reducer The reducer of the scan, as scan_kernel takes it.
 * @tparam Out The element type of the result.
 * @tparam In The element type of the value.
 */
template <typename Reducer, typename Out, typename In>
class scan_loop_functor
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param kernel The arithmetic of the scan.
	 * @param plan The planned iteration.
	 * @param minimum_block_count The fewest positions of a slab worth a
	 * thread of their own. Not zero.
	 */
	scan_loop_functor(
		scan_kernel<Reducer> kernel,
		scan_layout_plan plan,
		std::size_t minimum_block_count
	);

	/**
	 * @brief Scan the value into the result.
	 *
	 * @param outputs Base pointer of the result.
	 * @param inputs Base pointer of the value.
	 * @param scratch No scratch is needed.
	 * @param pool The threads to spread the scan over.
	 */
	void operator()(
		const std::tuple<Out*> &outputs,
		const std::tuple<const In*> &inputs,
		const std::tuple<> &scratch,
		thread_pool &pool
	) const;

private:
	void scan_batch_element(
		const loop_schedule &inner,
		Out *result,
		const In *value
	) const;

	void scan_block(
		std::size_t begin,
		std::size_t end,
		Out *result,
		const In *value
	) const;

	template <typename Strides>
	void scan_runs(
		span<const scan_run<2>> runs,
		const Strides &strides,
		Out *result,
		const In *value
	) const;

	REXLIB_NO_UNIQUE_ADDRESS scan_kernel<Reducer> m_kernel;
	scan_layout_plan m_plan;
	std::size_t m_minimum_block_count;
};

} // namespace cpu
} // namespace rexlib

#include "scan_loop_functor.inl"
