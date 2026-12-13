// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/skeletons/batched_core/batched_core_indexing_tags.hpp>

#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>
#include <tuple>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Runs a batch element kernel over the batch of a plan.
 *
 * It is the functor of a functor_program. A call drives a batch loop over
 * the batch layout of the plan and invokes the kernel once per batch
 * element.
 *
 * @tparam Kernel The batch element kernel, as batched_core_program_builder
 * describes it.
 * @tparam CoreIndexing The index within the core the plan was made for.
 * @tparam Outputs type_list of the output element types.
 * @tparam Inputs type_list of the input element types.
 */
template <
	typename Kernel,
	typename CoreIndexing,
	typename Outputs,
	typename Inputs
>
class batched_core_loop_functor;

template <
	typename Kernel,
	typename CoreIndexing,
	typename... Outs,
	typename... Ins
>
class batched_core_loop_functor<
	Kernel,
	CoreIndexing,
	type_list<Outs...>,
	type_list<Ins...>
>
{
public:
	/**
	 * @brief Construct the functor of a program.
	 *
	 * @param kernel The batch element kernel.
	 * @param plan The planned iteration.
	 */
	batched_core_loop_functor(Kernel kernel, batched_core_layout_plan plan);

	/**
	 * @brief Run the kernel over every batch element.
	 *
	 * @param outputs The base pointer of each output.
	 * @param inputs The base pointer of each input.
	 * @param pool The pool to spread the work over.
	 */
	void operator()(
		std::tuple<Outs*...> outputs,
		std::tuple<const Ins*...> inputs,
		std::tuple<>,
		thread_pool &pool
	) const;

private:
	template <std::size_t... OutputIndices, std::size_t... InputIndices>
	void run(
		const std::tuple<Outs*...> &outputs,
		const std::tuple<const Ins*...> &inputs,
		thread_pool &pool,
		std::index_sequence<OutputIndices...> output_indices,
		std::index_sequence<InputIndices...> input_indices
	) const;

	REXLIB_NO_UNIQUE_ADDRESS Kernel m_kernel;
	batched_core_layout_plan m_plan;
};

} // namespace cpu
} // namespace rexlib

#include "batched_core_loop_functor.inl"
