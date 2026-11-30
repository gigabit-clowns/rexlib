// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>
#include <backends/cpu/skeletons/batched_core/core_map_kernel.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/attributes.hpp>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Kernel factory of batched_core_program_builder for operations that
 * map the core of every batch element.
 *
 * It makes a core_map_kernel from the maker its own factory returns.
 *
 * @tparam MakerFactory Factory of the maker, invoked as
 * `factory(operation, output_types, input_types, plan)`.
 * @tparam CoreIndexing The index within the core, the same the builder is
 * given.
 */
template <typename MakerFactory, typename CoreIndexing = no_index_tag>
class core_map_kernel_factory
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
	 * @return The core_map_kernel of the maker.
	 */
	template <typename Op, typename... Outs, typename... Ins>
	auto operator()(
		const Op &operation,
		type_list<Outs...> output_types,
		type_list<Ins...> input_types,
		const batched_core_layout_plan &plan
	) const;

private:
	REXLIB_NO_UNIQUE_ADDRESS MakerFactory m_maker_factory;
};

} // namespace cpu
} // namespace rexlib

#include "core_map_kernel_factory.inl"
