// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/scan/scan_kernel.hpp>
#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/platform/attributes.hpp>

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
 * element whose slabs hold one element is scanned as a line. Otherwise its
 * slabs are computed one after another, each with an elementwise loop.
 *
 * The threads take the batch elements where there are enough of them, and
 * the elements of a slab otherwise. Every element is computed from the same
 * operands in either case, so the result does not depend on the threads.
 *
 * The result may be the value.
 *
 * @tparam Fold The fold of the scan, as scan_kernel takes it.
 * @tparam Out The element type of the result.
 * @tparam In The element type of the value.
 */
template <typename Fold, typename Out, typename In>
class scan_loop_functor
{
public:
	/**
	 * @brief Construct the functor.
	 *
	 * @param kernel The arithmetic of the scan.
	 * @param plan The planned iteration.
	 */
	scan_loop_functor(scan_kernel<Fold> kernel, scan_layout_plan plan);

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

	void scan_slabs(
		const loop_schedule &inner,
		Out *result,
		const In *value
	) const;

	REXLIB_NO_UNIQUE_ADDRESS scan_kernel<Fold> m_kernel;
	scan_layout_plan m_plan;
};

} // namespace cpu
} // namespace rexlib

#include "scan_loop_functor.inl"
