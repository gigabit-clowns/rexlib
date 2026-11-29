// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/core_reduce_map_kernel.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/attributes.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for operations that
 * reduce the core of every batch element to statistics, and then map that
 * core with them.
 *
 * It makes a core_reduce_map_kernel from the kernel its own factory
 * returns.
 *
 * @tparam KernelFactory Factory of the kernel making the reductions and the
 * map, invoked as `factory(operation, output_types, input_types, plan)`.
 * @tparam ReductionIndexing The index handed to the reduction kernels.
 * @tparam CoreIndexing The index within the core, the same the builder is
 * given.
 */
template <
	typename KernelFactory,
	typename ReductionIndexing = no_index_tag,
	typename CoreIndexing = no_index_tag
>
class core_reduce_map_kernel_factory
{
public:
	/**
	 * @brief Make the batch element kernel of a program.
	 *
	 * @tparam Op The operation.
	 * @tparam Outs Element types of the outputs.
	 * @tparam Ins Element types of the inputs.
	 * @param operation The operation.
	 * @param output_types Element types of the outputs.
	 * @param input_types Element types of the inputs.
	 * @param plan The plan of the program.
	 * @return The core_reduce_map_kernel of the kernel.
	 */
	template <typename Op, typename... Outs, typename... Ins>
	auto operator()(
		const Op &operation,
		type_list<Outs...> output_types,
		type_list<Ins...> input_types,
		const batched_core_layout_plan &plan
	) const;

private:
	REXLIB_NO_UNIQUE_ADDRESS KernelFactory m_kernel_factory;
};

} // namespace cpu
} // namespace rexlib

#include "core_reduce_map_kernel_factory.inl"
